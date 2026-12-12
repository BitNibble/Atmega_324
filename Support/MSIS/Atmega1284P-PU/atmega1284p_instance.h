/********************************************************************
	ATMEGA 1284P INSTANCE
Author:   <sergio.salazar.santos@gmail.com>
License:  GNU General Public License
Hardware: Atmega 1284P (Compatible with 1284/1284P)
Date:	  12122026
********************************************************************/
#ifndef _ATMEGA1284P_INSTANCE_H_
	#define _ATMEGA1284P_INSTANCE_H_

/*** Library ***/
#include "atmega1284p_register.h"
#include <avr/sfr_defs.h>

/*** Define & Macro ***/
#define REG_GAP_NAME2(x, y) x##y
#define REG_GAP_NAME(x, y) REG_GAP_NAME2(x, y)
#define REG_GAP(start, end) uint8_t REG_GAP_NAME(_r, __LINE__)[(end - start) - 1]

/*****************************/
/**** MAIN HARDWARE LAYER ****/
/*****************************/
// GPWR
typedef volatile struct {
	uint8_t r0; // 0x00
	uint8_t r1; // 0x01
	uint8_t r2; // 0x02
	uint8_t r3; // 0x03
	uint8_t r4; // 0x04
	uint8_t r5; // 0x05
	uint8_t r6; // 0x06
	uint8_t r7; // 0x07
	uint8_t r8; // 0x08
	uint8_t r9; // 0x09
	uint8_t r10; // 0x0A
	uint8_t r11; // 0x0B
	uint8_t r12; // 0x0C
	uint8_t r13; // 0x0D
	uint8_t r14; // 0x0E
	uint8_t r15; // 0x0F
	uint8_t r16; // 0x10
	uint8_t r17; // 0x11
	uint8_t r18; // 0x12
	uint8_t r19; // 0x13
	uint8_t r20; // 0x14
	uint8_t r21; // 0x15
	uint8_t r22; // 0x16
	uint8_t r23; // 0x17
	uint8_t r24; // 0x18
	uint8_t r25; // 0x19
	uint16_t X; // 0x1A 0x1B
	uint16_t Y; // 0x1C 0x1D
	uint16_t Z; // 0x1E 0x1F
} Atmega1284P_GPWR;

// Indirect Address Register
typedef volatile struct {
	uint16_t X; // 0x1A 0x1B
	uint16_t Y; // 0x1C 0x1D
	uint16_t Z; // 0x1E 0x1F
} Atmega1284P_GPIAR;

// Analog Comparator (AC) - Base 0x0050
typedef volatile struct {
	ACSR_TypeDef acsr; // 0x50
	uint8_t fill1[42]; // (0x7B - 0x50) - 1
	ADCSRB_TypeDef adcsrb; // 0x7B (ACME bit)
	uint8_t fill2[3]; // (0x7F - 0x7B) - 1
	DIDR1_TypeDef didr1; // 0x7F
} Atmega1284P_AnalogComparator;

// Analog to Digital Converter (ADC) - Base 0x0078
typedef volatile struct {
	U_dbyte adc; // 0x78 0x79
	ADCSRA_TypeDef adcsra; // 0x7A
	ADCSRB_TypeDef adcsrb; // 0x7B
	ADMUX_TypeDef admux; // 0x7C
	uint8_t fill; // (0x7E - 0x7C) - 1
	DIDR0_TypeDef didr0; // 0x7E
} Atmega1284P_AnalogToDigitalConverter;

// Boot loader (BOOT_LOAD) - Base 0x0057
typedef volatile struct {
	SPMCSR_TypeDef spmcsr; // 0x57
} Atmega1284P_BootLoader;

// CPU Register (CPU) - Base 0x003E
typedef volatile struct {
	U_byte gpior0; // 0x3E
	uint8_t fill1[11]; // (0x4A - 0x3E) - 1
	U_byte gpior1; // 0x4A
	U_byte gpior2; // 0x4B
	uint8_t fill2[7]; // (0x53 - 0x4B) - 1
	SMCR_TypeDef smcr; // 0x53
	MCUSR_TypeDef mcucsr; // 0x54
	MCUCR_TypeDef mcucr; // 0x55
	uint8_t fill3[5]; // (0x5B - 0x55) - 1
	RAMPZ_TypeDef rampz; // 0x5B
	uint8_t fill4; // (0x5D - 0x5B) - 1
	U_dbyte sp; // 0x5D 0x5E
	SREG_TypeDef sreg; // 0x5F
	uint8_t fill5; // (0x61 - 0x5F) - 1
	CLKPR_TypeDef clkpr; // 0x61
	uint8_t fill6[2]; // (0x64 - 0x61) - 1
	PRR0_TypeDef prr0; // 0x64
	PRR1_TypeDef prr1; // 0x65
	U_byte osccal; // 0x66
} Atmega1284P_CPURegister;

// EEPROM (EEPROM) - Base 0x003F
typedef volatile struct {
	EECR_TypeDef eecr; // 0x3F
	U_byte eedr; // 0x40
	U_dbyte eear; // 0x41 0x42
} Atmega1284P_Eeprom;

// External Interrupts (EXINT) - Base 0x003B
typedef volatile struct {
	PCIFR_TypeDef pcifr; // 0x3B
	EIFR_TypeDef eifr; // 0x3C
	EIMSK_TypeDef eimsk; // 0x3D
	uint8_t fill1[42]; // (0x68 - 0x3D) - 1
	PCICR_TypeDef pcicr; // 0x68
	EICRA_TypeDef eicra; // 0x69
	uint8_t fill2; // (0x6B - 0x69) - 1
	U_byte pcmsk0; // 0x6B
	U_byte pcmsk1; // 0x6C
	U_byte pcmsk2; // 0x6D
	uint8_t fill3[5]; // (0x73 - 0x6D) - 1
	U_byte pcmsk3; // 0x73
} Atmega1284P_ExternalInterrupt;

// I/O Port (PORTA) - Base 0x0020
typedef volatile struct {
	U_byte pin; // 0x20
	U_byte ddr; // 0x21
	U_byte port; // 0x22
} Atmega1284P_PORTA;

// I/O Port (PORTB) - Base 0x0023
typedef volatile struct {
	U_byte pin; // 0x23
	U_byte ddr; // 0x24
	U_byte port; // 0x25
} Atmega1284P_PORTB;

// I/O Port (PORTC) - Base 0x0026
typedef volatile struct {
	U_byte pin; // 0x26
	U_byte ddr; // 0x27
	U_byte port; // 0x28
} Atmega1284P_PORTC;

// I/O Port (PORTD) - Base 0x0029
typedef volatile struct {
	U_byte pin; // 0x29
	U_byte ddr; // 0x2A
	U_byte port; // 0x2B
} Atmega1284P_PORTD;

// JTAG Interface (JTAG) - Base 0x0051
typedef volatile struct {
	U_byte ocdr; // 0x51
	uint8_t fill[2]; // (0x54 - 0x51) - 1
	MCUSR_TypeDef mcusr; // 0x54
	MCUCR_TypeDef mcucr; // 0x55
} Atmega1284P_JtagInterface;

// Other Registers (MISC) - Base 0x0043
typedef volatile struct {
	GTCCR_TypeDef gtccr; // 0x43
} Atmega1284P_OtherRegister;

// Serial Peripheral Interface (SPI) - Base 0x004C
typedef volatile struct {
	SPCR_TypeDef spcr; // 0x4C
	SPSR_TypeDef spsr; // 0x4D
	U_byte spdr; // 0x4E
} Atmega1284P_SerialPeripheralInterface;

// Timer/Counter, 16-bit (TC1) - Base 0x0036
typedef volatile struct {
	TIFR1_TypeDef tifr1; // 0x36
	uint8_t fill1[12]; // (0x43 - 0x36) - 1
	GTCCR_TypeDef gtccr; // 0x43
	uint8_t fill2[43]; // (0x6F - 0x43) - 1
	TIMSK1_TypeDef timsk1; // 0x6F
	uint8_t fill3[16]; // (0x80 - 0x6F) - 1
	TCCR1A_TypeDef tccr1a; // 0x80
	TCCR1B_TypeDef tccr1b; // 0x81
	TCCR1C_TypeDef tccr1c; // 0x82
	uint8_t fill4; // (0x84 - 0x82) - 1
	U_dbyte tcnt1; // 0x84 0x85
	U_dbyte icr1; // 0x86 0x87
	U_dbyte ocr1a; // 0x88 0x89
	U_dbyte ocr1b; // 0x8A 0x8B
} Atmega1284P_TimerCounter1;

// Timer/Counter, 16-bit (TC3) - Base 0x0038
typedef volatile struct {
	TIFR3_TypeDef tifr3; // 0x38
	uint8_t fill1[10]; // (0x43 - 0x38) - 1
	GTCCR_TypeDef gtccr; // 0x43
	uint8_t fill2[45]; // (0x71 - 0x43) - 1
	TIMSK3_TypeDef timsk3; // 0x71
	uint8_t fill3[30]; // (0x90 - 0x71) - 1
	TCCR3A_TypeDef tccr3a; // 0x90
	TCCR3B_TypeDef tccr3b; // 0x91
	TCCR3C_TypeDef tccr3c; // 0x92
	uint8_t fill4; // (0x94 - 0x92) - 1
	U_dbyte tcnt3; // 0x94 0x95
	U_dbyte icr3; // 0x96 0x97
	U_dbyte ocr3a; // 0x98 0x99
	U_dbyte ocr3b; // 0x9A 0x9B
} Atmega1284P_TimerCounter3;

// Timer/Counter, 8-bit A sync (TC2) - Base 0x0037
typedef volatile struct {
	TIFR2_TypeDef tifr2; // 0x37
	uint8_t fill1[11]; // (0x43 - 0x37) - 1
	GTCCR_TypeDef gtccr; // 0x43
	uint8_t fill2[44]; // (0x70 - 0x43) - 1
	TIMSK2_TypeDef timsk2; // 0x70
	uint8_t fill3[63]; // (0xB0 - 0x70) - 1
	TCCR2A_TypeDef tccr2a; // 0xB0
	TCCR2B_TypeDef tccr2b; // 0xB1
	U_byte tcnt2; // 0xB2
	U_byte ocr2a; // 0xB3
	U_byte ocr2b; // 0xB4
	uint8_t fill4; // (0xB6 - 0xB4) - 1
	ASSR_TypeDef assr; // 0xB6
} Atmega1284P_TimerCounter2;

// Timer/Counter, 8-bit (TC0) - Base 0x0035
typedef volatile struct {
	TIFR0_TypeDef tifr0; // 0x35
	uint8_t fill1[13]; // (0x43 - 0x35) - 1
	GTCCR_TypeDef gtccr; // 0x43
	TCCR0A_TypeDef tccr0a; // 0x44
	TCCR0B_TypeDef tccr0b; // 0x45
	U_byte tcnt0; // 0x46
	U_byte ocr0a; // 0x47
	U_byte ocr0b; // 0x48
	uint8_t fill2[37]; // (0x6E - 0x48) - 1
	TIMSK0_TypeDef timsk0; // 0x6E
} Atmega1284P_TimerCounter0;

// Two Wire Serial Interface (TWI) - Base 0x00B8
typedef volatile struct {
	U_byte twbr; // 0xB8
	TWSR_TypeDef twsr; // 0xB9
	TWAR_TypeDef twar; // 0xBA
	U_byte twdr; // 0xBB
	TWCR_TypeDef twcr; // 0xBC
	TWAMR_TypeDef twamr; // 0xBD
} Atmega1284P_TwoWireSerialInterface;

// USART (USART0) - Base 0x00C0
typedef volatile struct {
	UCSR0A_TypeDef ucsr0a; // 0xC0
	UCSR0B_TypeDef ucsr0b; // 0xC1
	UCSR0C_TypeDef ucsr0c; // 0xC2
	uint8_t fill; // (0xC4 - 0xC2) - 1
	U_dbyte ubrr0; // 0xC4 0xC5
	U_byte udr0; // 0xC6
} Atmega1284P_Usart0;

// USART (USART1) - Base 0x00C8
typedef volatile struct {
	UCSR1A_TypeDef ucsr1a; // 0xC8
	UCSR1B_TypeDef ucsr1b; // 0xC9
	UCSR1C_TypeDef ucsr1c; // 0xCA
	uint8_t fill; // (0xCC - 0xCA) - 1
	U_dbyte ubrr1; // 0xCC 0xCD
	U_byte udr1; // 0xCE
} Atmega1284P_Usart1;

// Watchdog Timer (WDT) - Base 0x0060
typedef volatile struct {
	WDTCSR_TypeDef wdtcsr; // 0x60
} Atmega1284P_WatchdogTimer;

#endif
/*** EOF ***/


