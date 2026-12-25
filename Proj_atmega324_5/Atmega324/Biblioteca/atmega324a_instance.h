/********************************************************************
ATMEGA 324A INSTANCE
Author:   <sergio.salazar.santos@gmail.com>
License:  GNU General Public License
Hardware: Atmega 324A (Compatible with 164A/324A/644A/1284)
Date:     25122026 (updated)
********************************************************************/
#ifndef _ATMEGA324A_INSTANCE_H_
#define _ATMEGA324A_INSTANCE_H_

#include "atmega324a_register.h"
#include <avr/sfr_defs.h>

#define ZERO       0U
#define ONE        1UL
#define TWO        2UL
#define NIBBLE_BITS 4U
#define BYTE_BITS   8U
#define DBYTE_BITS  16U
#define WORD_BITS   32U

typedef volatile struct { uint16_t X; uint16_t Y; uint16_t Z; } Atmega324A_GPIAR;

typedef volatile struct {
	ACSR_TypeDef acsr;
	uint8_t fill1[42];
	ADCSRB_TypeDef adcsrb;
	uint8_t fill2[3];
	DIDR1_TypeDef didr1;
} Atmega324A_AnalogComparator;

typedef volatile struct {
	U_dbyte adc;
	ADCSRA_TypeDef adcsra;
	ADCSRB_TypeDef adcsrb;
	ADMUX_TypeDef admux;
	uint8_t fill;
	DIDR0_TypeDef didr0;
} Atmega324A_AnalogToDigitalConverter;

typedef volatile struct { SPMCSR_TypeDef spmcsr; } Atmega324A_BootLoader;

typedef volatile struct {
	U_byte gpior0;
	uint8_t fill1[11];
	U_byte gpior1;
	U_byte gpior2;
	uint8_t fill2[7];
	SMCR_TypeDef smcr;
	MCUSR_TypeDef mcucsr;
	MCUCR_TypeDef mcucr;
	uint8_t fill3[7];
	U_dbyte sp;
	SREG_TypeDef sreg;
	uint8_t fill4;
	CLKPR_TypeDef clkpr;
	uint8_t fill5[2];
	PRR0_TypeDef prr0;
	uint8_t fill6;
	U_byte osccal;
} Atmega324A_CPURegister;

typedef volatile struct { EECR_TypeDef eecr; U_byte eedr; U_dbyte eear; } Atmega324A_Eeprom;

typedef volatile struct {
	PCIFR_TypeDef pcifr;
	EIFR_TypeDef eifr;
	EIMSK_TypeDef eimsk;
	uint8_t fill1[42];
	PCICR_TypeDef pcicr;
	EICRA_TypeDef eicra;
	uint8_t fill2;
	U_byte pcmsk0;
	U_byte pcmsk1;
	U_byte pcmsk2;
	uint8_t fill3[5];
	U_byte pcmsk3;
} Atmega324A_ExternalInterrupt;

typedef volatile struct { U_byte pin; U_byte ddr; U_byte port; } Atmega324A_PORTA;
typedef volatile struct { U_byte pin; U_byte ddr; U_byte port; } Atmega324A_PORTB;
typedef volatile struct { U_byte pin; U_byte ddr; U_byte port; } Atmega324A_PORTC;
typedef volatile struct { U_byte pin; U_byte ddr; U_byte port; } Atmega324A_PORTD;

typedef volatile struct {
	U_byte ocdr;
	uint8_t fill[2];
	MCUSR_TypeDef mcusr;
	MCUCR_TypeDef mcucr;
} Atmega324A_JtagInterface;

typedef volatile struct { GTCCR_TypeDef gtccr; } Atmega324A_OtherRegister;
typedef volatile struct { SPCR_TypeDef spcr; SPSR_TypeDef spsr; U_byte spdr; } Atmega324A_SerialPeripheralInterface;

typedef volatile struct {
	TIFR1_TypeDef tifr1;
	uint8_t fill1[12];
	GTCCR_TypeDef gtccr;
	uint8_t fill2[43];
	TIMSK1_TypeDef timsk1;
	uint8_t fill3[16];
	TCCR1A_TypeDef tccr1a;
	TCCR1B_TypeDef tccr1b;
	TCCR1C_TypeDef tccr1c;
	uint8_t fill4;
	U_dbyte tcnt1;
	U_dbyte icr1;
	U_dbyte ocr1a;
	U_dbyte ocr1b;
} Atmega324A_TimerCounter1;

typedef volatile struct {
	TIFR2_TypeDef tifr2;
	uint8_t fill1[11];
	GTCCR_TypeDef gtccr;
	uint8_t fill2[44];
	TIMSK2_TypeDef timsk2;
	uint8_t fill3[63];
	TCCR2A_TypeDef tccr2a;
	TCCR2B_TypeDef tccr2b;
	U_byte tcnt2;
	U_byte ocr2a;
	U_byte ocr2b;
	uint8_t fill4;
	ASSR_TypeDef assr;
} Atmega324A_TimerCounter2;

typedef volatile struct {
	TIFR0_TypeDef tifr0;
	uint8_t fill1[13];
	GTCCR_TypeDef gtccr;
	TCCR0A_TypeDef tccr0a;
	TCCR0B_TypeDef tccr0b;
	U_byte tcnt0;
	U_byte ocr0a;
	U_byte ocr0b;
	uint8_t fill2[37];
	TIMSK0_TypeDef timsk0;
} Atmega324A_TimerCounter0;

typedef volatile struct {
	U_byte twbr;
	TWSR_TypeDef twsr;
	TWAR_TypeDef twar;
	U_byte twdr;
	TWCR_TypeDef twcr;
	TWAMR_TypeDef twamr;
} Atmega324A_TwoWireSerialInterface;

typedef volatile struct {
	UCSR0A_TypeDef ucsr0a;
	UCSR0B_TypeDef ucsr0b;
	UCSR0C_TypeDef ucsr0c;
	uint8_t fill;
	U_dbyte ubrr0;
	U_byte udr0;
} Atmega324A_Usart0;

typedef volatile struct {
	UCSR1A_TypeDef ucsr1a;
	UCSR1B_TypeDef ucsr1b;
	UCSR1C_TypeDef ucsr1c;
	uint8_t fill;
	U_dbyte ubrr1;
	U_byte udr1;
} Atmega324A_Usart1;

typedef volatile struct { WDTCSR_TypeDef wdtcsr; } Atmega324A_WatchdogTimer;

#endif
/*** EOF ***/

