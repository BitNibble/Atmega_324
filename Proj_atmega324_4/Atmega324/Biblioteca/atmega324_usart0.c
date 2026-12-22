/*************************************************************************
	ATMEGA 324 USART0
Author:   <sergio.salazar.santos@gmail.com>
License:  GNU General Public License
Hardware: ATmega324
Update:   21/12/2026
*************************************************************************/
/*** Library ***/
#include "atmega324_usart0.h"
#include "buffer.h"
#include <string.h>

/*** Variable ***/
static USART0 usart0_setup;

static BUFF rx0buff;
static volatile UARTvar UART0_Rx;

static UARTvar UART0_RxBuf[UART0_RX_BUFFER_SIZE + 1] = {0};
static volatile uint8_t UART0_LastRxError;
static volatile uint8_t uart0flag;

/*** Procedure & Function declaration ***/
UARTvar uart0_read(void);
UARTvar uart0_getch(void);
UARTvar* uart0_gets(void);
void uart0_rxflush(void);
void uart0_write(UARTvar data);
void uart0_putch(UARTvar c);
void uart0_puts(UARTvar* s);
/*** Complimentary function ***/
uint8_t USART0ReceiveComplete(void);
uint8_t USART0TransmitComplete(void);
uint8_t USART0DataRegisterEmpty(void);
uint8_t USART0FrameError(void);
uint8_t USART0DataOverRun(void);
uint8_t USART0ParityError(void);
uint8_t USART0ReadErrors(void);
void USART0ClearErrors(void);
void USART0DoubleTransmissionSpeed(void);
void USART0_RXC(void);
void USART0_UDRE(void);

/*** Handler ***/
void usart0_enable( uint32_t baud, unsigned int FDbits, unsigned int Stopbits, unsigned int Parity )
{
	uint16_t ubrr = 0;

	ATOMIC_BLOCK(ATOMIC_RESTORESTATE)
	{
		// Power up USART0 (PRUSART0 = bit 1 of PRR0)
		dev()->cpu->prr0.var &= ~(1 << PRUSART0);

		// Disable USART0 while reconfiguring
		dev()->usart0->ucsr0b.var = 0x00;

		// Configure TXD0 (PD1) as output, RXD0 (PD0) as input with pull-up
		dev()->gpiod->ddr.var  |= (1 << 1);
		dev()->gpiod->ddr.var  &= ~(1 << 0);
		dev()->gpiod->port.var |= (1 << 0);

		uart0flag = 1;
		UART0_Rx = 0;
		UART0_LastRxError = 0;
		rx0buff = buff_enable( UART0_RX_BUFFER_SIZE, UART0_RxBuf );

		// V-table
		usart0_setup.read    = uart0_read;
		usart0_setup.getch   = uart0_getch;
		usart0_setup.gets    = uart0_gets;
		usart0_setup.rxflush = uart0_rxflush;
		usart0_setup.write   = uart0_write;
		usart0_setup.putch   = uart0_putch;
		usart0_setup.puts    = uart0_puts;

		// Set baud rate (use 2x speed for high baud rates >= 57600)
		if ( baud >= 57600UL ) {
			USART0DoubleTransmissionSpeed();
			ubrr = BAUDRATEdouble(baud);
		} else {
			dev()->usart0->ucsr0a.var = 0x00;
			ubrr = BAUDRATEnormal(baud);
		}
		dev()->usart0->ubrr0.var = ubrr;

		// Set frame format
		dev()->usart0->ucsr0c.var = 0x00;
		switch(FDbits){
			case 9:
				dev()->usart0->ucsr0b.var |= (1 << UCSZ02);
				dev()->usart0->ucsr0c.var |= (3 << UCSZ00);
				break;
			case 7:
				dev()->usart0->ucsr0c.var |= (1 << UCSZ01);
				break;
			case 6:
				dev()->usart0->ucsr0c.var |= (1 << UCSZ00);
				break;
			case 5:
				break;
			case 8:
			default:
				dev()->usart0->ucsr0c.var |= (3 << UCSZ00);
				break;
		}
		if(Stopbits == 2){
			dev()->usart0->ucsr0c.var |= (1 << USBS0);
		}
		switch(Parity){
			case 1: // ODD
			case 3:
				dev()->usart0->ucsr0c.var |= (3 << UPM00);
				break;
			case 2: // EVEN
				dev()->usart0->ucsr0c.var |= (1 << UPM01);
				break;
			case 0: // NONE
			default:
				break;
		}

		irq()->uart->usart0->rxc  = USART0_RXC;
		irq()->uart->usart0->udre = USART0_UDRE;

		// Enable receiver, transmitter, and RX complete interrupt
		dev()->usart0->ucsr0b.var |= (1 << RXCIE0) | (1 << RXEN0) | (1 << TXEN0);
	}

	dev()->cpu->sreg.par.i = 1;
}

USART0* usart0(void){ return &usart0_setup; }

/*** Procedure & Function definition ***/
UARTvar uart0_read(void)
{
	UARTvar c;
	ATOMIC_BLOCK(ATOMIC_RESTORESTATE)
	{
		c = UART0_Rx;
		UART0_Rx = 0;
	}
	return c;
}
UARTvar uart0_getch(void)
{
	return uart0_read();
}
UARTvar* uart0_gets(void)
{
	return rx0buff.raw(&rx0buff.par);
}
void uart0_rxflush(void)
{
	ATOMIC_BLOCK(ATOMIC_RESTORESTATE)
	{
		rx0buff.flush(&rx0buff.par);
		UART0_LastRxError = 0;
	}
}
void uart0_write(UARTvar data)
{
	uint16_t timeout;
	for( timeout = 10000U; !USART0DataRegisterEmpty() && timeout; timeout-- );
	dev()->usart0->udr0.var = data;
}
void uart0_putch(UARTvar c)
{
	uart0_write(c);
}
void uart0_puts(UARTvar* s)
{
	while(*s){
		uart0_putch(*(s++));
	}
}

/*** Interrupt ***/
void USART0_RXC(void)
{
	uint8_t usr = USART0ReadErrors();
	if(usr){ UART0_LastRxError = usr; }

	UART0_Rx = dev()->usart0->udr0.var;
	rx0buff.push(&rx0buff.par, UART0_Rx);
}

void USART0_UDRE(void)
{
	dev()->usart0->ucsr0b.var &= ~(1 << UDRIE0);
}

/*** Complimentary function ***/
char* usart0_messageprint(USART0* uart, char* oneshot, char* msg, const char* endl)
{
	char* ptr;
	uint8_t length;
	uint8_t endlength = strlen(endl);
	if(uart0flag){ *oneshot = 0; uart0flag = 0; uart->rxflush(); }
	ptr = uart->gets();
	length = strlen(ptr);
	if(length >= endlength){
		if( !strcmp( ptr+(length-endlength), endl ) ){
			strcpy(oneshot, ptr); strcpy(msg, ptr); uart0flag = 0xFF;
		}
	}
	return ptr;
}

/*** Auxiliar ***/
uint8_t USART0ReceiveComplete(void)
{
	return (dev()->usart0->ucsr0a.var & (1 << RXC0));
}
uint8_t USART0TransmitComplete(void)
{
	return (dev()->usart0->ucsr0a.var & (1 << TXC0));
}
uint8_t USART0DataRegisterEmpty(void)
{
	return (dev()->usart0->ucsr0a.var & (1 << UDRE0));
}
uint8_t USART0FrameError(void)
{
	return (dev()->usart0->ucsr0a.var & (1 << FE0));
}
uint8_t USART0DataOverRun(void)
{
	return (dev()->usart0->ucsr0a.var & (1 << DOR0));
}
uint8_t USART0ParityError(void)
{
	return (dev()->usart0->ucsr0a.var & (1 << UPE0));
}
uint8_t USART0ReadErrors(void)
{
	return (dev()->usart0->ucsr0a.var & ((1 << FE0) | (1 << DOR0) | (1 << UPE0)));
}
void USART0ClearErrors(void)
{
	UART0_LastRxError = 0;
}
void USART0DoubleTransmissionSpeed(void)
{
	dev()->usart0->ucsr0a.var = (1 << U2X0);
}

/*** EOF ***/

