/*************************************************************************
	ATMEGA 324 USART1
Author:   <sergio.salazar.santos@gmail.com>
License:  GNU General Public License
Hardware: ATmega324
Update:   21/12/2026
*************************************************************************/
/*** Library ***/
#include "atmega324_usart1.h"
#include "buffer.h"
#include <string.h>

/*** Variable ***/
static USART1 usart1_setup;

static BUFF rx1buff;
static volatile UARTvar UART1_Rx;

static UARTvar UART1_RxBuf[UART1_RX_BUFFER_SIZE + 1] = {0};
static volatile uint8_t UART1_LastRxError;
static volatile uint8_t uart1flag;

/*** Procedure & Function declaration ***/
UARTvar uart1_read(void);
UARTvar uart1_getch(void);
UARTvar* uart1_gets(void);
void uart1_rxflush(void);
void uart1_write(UARTvar data);
void uart1_putch(UARTvar c);
void uart1_puts(UARTvar* s);
/*** Complimentary function ***/
uint8_t USART1ReceiveComplete(void);
uint8_t USART1TransmitComplete(void);
uint8_t USART1DataRegisterEmpty(void);
uint8_t USART1FrameError(void);
uint8_t USART1DataOverRun(void);
uint8_t USART1ParityError(void);
uint8_t USART1ReadErrors(void);
void USART1ClearErrors(void);
void USART1DoubleTransmissionSpeed(void);
void USART1_RXC(void);
void USART1_UDRE(void);

/*** Handler ***/
void usart1_enable( uint32_t baud, unsigned int FDbits, unsigned int Stopbits, unsigned int Parity )
{
	uint16_t ubrr = 0;

	ATOMIC_BLOCK(ATOMIC_RESTORESTATE)
	{
		// Power up USART1 (PRUSART1 = bit 4 of PRR0)
		dev()->cpu->prr0.var &= ~(1 << PRUSART1);

		// Disable USART1 while reconfiguring
		dev()->usart1->ucsr1b.var = 0x00;

		// Configure TXD1 (PD3) as output, RXD1 (PD2) as input with pull-up
		dev()->gpiod->ddr.var  |= (1 << 3);
		dev()->gpiod->ddr.var  &= ~(1 << 2);
		dev()->gpiod->port.var |= (1 << 2);

		uart1flag = 1;
		UART1_Rx = 0;
		UART1_LastRxError = 0;
		rx1buff = buff_enable( UART1_RX_BUFFER_SIZE, UART1_RxBuf );

		// V-table
		usart1_setup.read    = uart1_read;
		usart1_setup.getch   = uart1_getch;
		usart1_setup.gets    = uart1_gets;
		usart1_setup.rxflush = uart1_rxflush;
		usart1_setup.write   = uart1_write;
		usart1_setup.putch   = uart1_putch;
		usart1_setup.puts    = uart1_puts;

		// Set baud rate (use 2x speed for high baud rates >= 57600)
		if ( baud >= 57600UL ) {
			USART1DoubleTransmissionSpeed();
			ubrr = BAUDRATEdouble(baud);
		} else {
			dev()->usart1->ucsr1a.var = 0x00;
			ubrr = BAUDRATEnormal(baud);
		}
		dev()->usart1->ubrr1.var = ubrr;

		// Set frame format
		dev()->usart1->ucsr1c.var = 0x00;
		switch(FDbits){
			case 9:
				dev()->usart1->ucsr1b.var |= (1 << UCSZ12);
				dev()->usart1->ucsr1c.var |= (3 << UCSZ10);
				break;
			case 7:
				dev()->usart1->ucsr1c.var |= (1 << UCSZ11);
				break;
			case 6:
				dev()->usart1->ucsr1c.var |= (1 << UCSZ10);
				break;
			case 5:
				break;
			case 8:
			default:
				dev()->usart1->ucsr1c.var |= (3 << UCSZ10);
				break;
		}
		if(Stopbits == 2){
			dev()->usart1->ucsr1c.var |= (1 << USBS1);
		}
		switch(Parity){
			case 1: // ODD
			case 3:
				dev()->usart1->ucsr1c.var |= (3 << UPM10);
				break;
			case 2: // EVEN
				dev()->usart1->ucsr1c.var |= (1 << UPM11);
				break;
			case 0: // NONE
			default:
				break;
		}

		irq()->uart->usart1->rxc  = USART1_RXC;
		irq()->uart->usart1->udre = USART1_UDRE;

		// Enable receiver, transmitter, and RX complete interrupt
		dev()->usart1->ucsr1b.var |= (1 << RXCIE1) | (1 << RXEN1) | (1 << TXEN1);
	}

	dev()->cpu->sreg.par.i = 1;
}

USART1* usart1(void){ return &usart1_setup; }

/*** Procedure & Function definition ***/
UARTvar uart1_read(void)
{
	UARTvar c;
	ATOMIC_BLOCK(ATOMIC_RESTORESTATE)
	{
		c = UART1_Rx;
		UART1_Rx = 0;
	}
	return c;
}
UARTvar uart1_getch(void)
{
	return uart1_read();
}
UARTvar* uart1_gets(void)
{
	return rx1buff.raw(&rx1buff.par);
}
void uart1_rxflush(void)
{
	ATOMIC_BLOCK(ATOMIC_RESTORESTATE)
	{
		rx1buff.flush(&rx1buff.par);
		UART1_LastRxError = 0;
	}
}
void uart1_write(UARTvar data)
{
	uint16_t timeout;
	for( timeout = 10000U; !USART1DataRegisterEmpty() && timeout; timeout-- );
	dev()->usart1->udr1.var = data;
}
void uart1_putch(UARTvar c)
{
	uart1_write(c);
}
void uart1_puts(UARTvar* s)
{
	while(*s){
		uart1_putch(*(s++));
	}
}

/*** Interrupt ***/
void USART1_RXC(void)
{
	uint8_t usr = USART1ReadErrors();
	if(usr){ UART1_LastRxError = usr; }

	UART1_Rx = dev()->usart1->udr1.var;
	rx1buff.push(&rx1buff.par, UART1_Rx);
}

void USART1_UDRE(void)
{
	dev()->usart1->ucsr1b.var &= ~(1 << UDRIE1);
}

/*** Complimentary function ***/
char* usart1_messageprint(USART1* uart, char* oneshot, char* msg, const char* endl)
{
	char* ptr;
	uint8_t length;
	uint8_t endlength = strlen(endl);
	if(uart1flag){ *oneshot = 0; uart1flag = 0; uart->rxflush(); }
	ptr = uart->gets();
	length = strlen(ptr);
	if(length >= endlength){
		if( !strcmp( ptr+(length-endlength), endl ) ){
			strcpy(oneshot, ptr); strcpy(msg, ptr); uart1flag = 0xFF;
		}
	}
	return ptr;
}

/*** Auxiliar ***/
uint8_t USART1ReceiveComplete(void)
{
	return (dev()->usart1->ucsr1a.var & (1 << RXC1));
}
uint8_t USART1TransmitComplete(void)
{
	return (dev()->usart1->ucsr1a.var & (1 << TXC1));
}
uint8_t USART1DataRegisterEmpty(void)
{
	return (dev()->usart1->ucsr1a.var & (1 << UDRE1));
}
uint8_t USART1FrameError(void)
{
	return (dev()->usart1->ucsr1a.var & (1 << FE1));
}
uint8_t USART1DataOverRun(void)
{
	return (dev()->usart1->ucsr1a.var & (1 << DOR1));
}
uint8_t USART1ParityError(void)
{
	return (dev()->usart1->ucsr1a.var & (1 << UPE1));
}
uint8_t USART1ReadErrors(void)
{
	return (dev()->usart1->ucsr1a.var & ((1 << FE1) | (1 << DOR1) | (1 << UPE1)));
}
void USART1ClearErrors(void)
{
	UART1_LastRxError = 0;
}
void USART1DoubleTransmissionSpeed(void)
{
	dev()->usart1->ucsr1a.var = (1 << U2X1);
}

/*** EOF ***/

