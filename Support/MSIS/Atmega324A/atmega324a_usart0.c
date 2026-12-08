/*************************************************************************
	ATMEGA 324A USART0
Author:   <sergio.salazar.santos@gmail.com>
License:  GNU General Public License
Hardware: ATmega324A
Update:   08/12/2026
*************************************************************************/
/*** Library ***/
#include "atmega324a_usart0.h"
#include "buffer.h"
#include <avr/interrupt.h>
#include <string.h>

/*** Variable ***/
static USART0 usart0_setup;

static BUFF rx0buff;
static UARTvar UART0_Rx;

static UARTvar UART0_RxBuf[UART0_RX_BUFFER_SIZE + 1] = {0};
static uint8_t UART0_LastRxError;
static uint8_t uart0flag;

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

/*** Handler ***/
void usart0_enable( uint32_t baud, unsigned int FDbits, unsigned int Stopbits, unsigned int Parity )
{
	uart0flag = 1;
	uint16_t ubrr = 0;
	U_word ubrr_reg;
	rx0buff = buff_enable( UART0_RX_BUFFER_SIZE, UART0_RxBuf );
	ubrr = BAUDRATEnormal(baud);
	// V-table
	usart0_setup.read = uart0_read;
	usart0_setup.getch = uart0_getch;
	usart0_setup.gets = uart0_gets;
	usart0_setup.rxflush = uart0_rxflush;
	usart0_setup.write = uart0_write;
	usart0_setup.putch = uart0_putch;
	usart0_setup.puts = uart0_puts;
	// Set baud rate
	if ( ubrr & 0x8000 ) {
   		USART0DoubleTransmissionSpeed(); // Enable 2x speed 
   		ubrr = BAUDRATEdouble(baud);
   	}
	ubrr_reg = writeHLbyte(ubrr);
	dev()->usart0->ubrr0h.var = ubrr_reg.par.h.var & 0x0F;
	dev()->usart0->ubrr0l.var = ubrr_reg.par.l.var;
	// Enable USART receiver and transmitter and receive complete interrupt
	dev()->usart0->ucsr0b.var = (1 << RXCIE0) | (1 << RXEN0) | (1 << TXEN0);
	
	#ifdef URSEL0 // Set frame format: asynchronous, 8 data, no parity, 1 stop bit
		dev()->usart0->ucsr0c.var = (1 << UMSEL0) | (3 << UCSZ00);
	#else
		switch(FDbits){
			case 9:
				dev()->usart0->ucsr0b.var |= (1 << UCSZ02);
				dev()->usart0->ucsr0c.var |= (3 << UCSZ00);
			break;
			case 8:
				dev()->usart0->ucsr0b.var &= ~(1 << UCSZ02);
				dev()->usart0->ucsr0c.var |= (3 << UCSZ00);
			break;
			case 7:
				dev()->usart0->ucsr0b.var &= ~(1 << UCSZ02);
				dev()->usart0->ucsr0c.var |= (1 << UCSZ01);
				dev()->usart0->ucsr0c.var &= ~(1 << UCSZ00);
			break;
			case 6:
				dev()->usart0->ucsr0b.var &= ~(1 << UCSZ02);
				dev()->usart0->ucsr0c.var &= ~(1 << UCSZ01);
				dev()->usart0->ucsr0c.var |= (1 << UCSZ00);
			break;
			case 5:
				dev()->usart0->ucsr0b.var &= ~(1 << UCSZ02);
				dev()->usart0->ucsr0c.var &= ~(3 << UCSZ00);
			break;
			default:
				dev()->usart0->ucsr0b.var &= ~(1 << UCSZ02);
				dev()->usart0->ucsr0c.var |= (3 << UCSZ00);
			break;
		}
		switch(Stopbits){
			case 1:
				dev()->usart0->ucsr0c.var &= ~(1 << USBS0);
			break;
			case 2:
				dev()->usart0->ucsr0c.var |= (1 << USBS0);
			break;	
			default:
				dev()->usart0->ucsr0c.var &= ~(1 << USBS0);
			break;
		}
		switch(Parity){
			case 0: // NONE
				dev()->usart0->ucsr0c.var &= ~(3 << UPM00);
			break;
			case 2: // EVEN
				dev()->usart0->ucsr0c.var |= (1 << UPM01);
				dev()->usart0->ucsr0c.var &= ~(1 << UPM00);
			break;
			case 3: // ODD
				dev()->usart0->ucsr0c.var |= (3 << UPM00);
			break;	
			default:
				dev()->usart0->ucsr0c.var &= ~(3 << UPM00);
			break;
		}
	#endif
	dev()->cpu->sreg.par.i = 1;
}

USART0* usart0(void){ return &usart0_setup; }

/*** Procedure & Function definition ***/
UARTvar uart0_read(void)
{
	UARTvar c;
	c = UART0_Rx;
	UART0_Rx = 0;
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
	rx0buff.flush(&rx0buff.par);
	UART0_LastRxError = 0;
}
void uart0_write(UARTvar data)
{
	uint16_t timeout;
	dev()->usart0->ucsr0b.var |= 1 << UDRIE0;
	dev()->usart0->udr0.var = data;
	for( timeout = 600; !USART0DataRegisterEmpty() && timeout; timeout-- ); // minimum -> +/- 450
	//for( ; !USART0DataRegisterEmpty(); ); // without timeout
}
void uart0_putch(UARTvar c)
{
	uart0_write(c);
}
void uart0_puts(UARTvar* s)
{
	char tmp;
	while(*s){
		tmp = *(s++);
		uart0_putch(tmp);
	}
}

/*** Interrupt ***/
ISR(USART0_RX_vect)
{
	unsigned char bit9;
	unsigned char usr;
	
	usr  = USART0ReadErrors();
	bit9 = dev()->usart0->ucsr0b.var;
	bit9 = 0x01 & (bit9 >> 1);
	(void)bit9;
	
	if(usr){ UART0_LastRxError = usr; }
	
	UART0_Rx = dev()->usart0->udr0.var;
	rx0buff.push(&rx0buff.par, UART0_Rx);
}

ISR(USART0_UDRE_vect)
{
	dev()->usart0->ucsr0b.var &= ~(1 << UDRIE0);
}

/*** Complimentary function ***/
char* usart0_messageprint(USART0* uart, char* oneshot, char* msg, const char* endl)
{
	char* ptr;
	uint8_t length;
	uint8_t endlength = strlen(endl);
	if(uart0flag){ *oneshot = 0; uart0flag = 0; uart->rxflush();} // the matrix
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
	return get_reg_block(dev()->usart0->ucsr0a.var, 3, 2);
}
void USART0ClearErrors(void)
{
	dev()->usart0->ucsr0a.var &= ~((1 << FE0) | (1 << DOR0) | (1 << UPE0));
}
void USART0DoubleTransmissionSpeed(void)
{
	dev()->usart0->ucsr0a.par.u2x0 = 1;
}

/*** EOF ***/
