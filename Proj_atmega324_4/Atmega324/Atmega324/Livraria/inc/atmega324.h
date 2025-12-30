/***********************************************************************
	ATMEGA 324
Author:   <sergio.salazar.santos@gmail.com>
License:  GNU General Public License
Hardware: Atmega324 by ETT ET-BASE
Date:     04/07/2025
***********************************************************************/
#ifndef _ATMEGA324_H_
	#define _ATMEGA324_H_

/*** Compiler ***/
#if (__GNUC__ * 100 + __GNUC_MINOR__) < 304
	#error "This library requires AVR-GCC 3.4 or later, update to newer AVR-GCC compiler !"
#endif

/*** Working Frequency ***/
#ifndef F_CPU
	#define F_CPU 16000000UL
#endif

/*** Library ***/
#include <avr/io.h>
#include <avr/boot.h>
#include <avr/fuse.h>
#include <avr/wdt.h>
#include <avr/eeprom.h>
#include <avr/pgmspace.h>
#include <avr/sleep.h>
#include <avr/interrupt.h>
#include <util/atomic.h>
#include <util/delay.h>

#include "atmega324_registers.h"
#include <avr/sfr_defs.h>

/*** Constant & Macro ***/
#define ZERO 0
#define ONE 1
#define TWO 2
#define NIBBLE_BITS 4
#define BYTE_BITS 8
#define WORD_BITS 16
#define DWORD_BITS 32
#define QWORD_BITS 64
#define SRAMSTART 0x0100
#define SRAMEND 0x08FF
// Macros for common operations
#define SET_REG(REG, HBITS)		(REG |= HBITS)
#define CLEAR_REG(REG, HBITS)	(REG &= ~HBITS)
#define READ_BIT(REG, BIT)		((REG >> BIT) & 1)
#define TOGGLE_REG(REG, HBITS)	(REG ^= HBITS)

/*****************************/
/**** MAIN HARDWARE LAYER ****/
/*****************************/
// GPIAR
typedef volatile struct {
	U_word X; // 0x001A 0x001B
	U_word Y; // 0x001C 0x001D
	U_word Z; // 0x001E 0x001F
} GPIAR_TypeDef;

// Analog Comparator (AC)
typedef volatile struct {
	ACSR_TypeDef acsr; // 0x0050
	uint8_t Reserved1[42]; // (0x007B - 0x0050) - 1
	ADCSRB_TypeDef adcsrb; // 0x007B
	uint8_t Reserved2[3]; // (0x007F - 0x007B) - 1
	DIDR1_TypeDef didr1; // 0x007F
} Atmega324AnalogComparator_TypeDef;

// Analog to Digital Converter (ADC)
typedef volatile struct {
	U_word adc; // 0x0078 0x0079
	ADCSRA_TypeDef adcsra; // 0x007A
	ADCSRB_TypeDef adcsrb; // 0c007B
	ADMUX_TypeDef admux; // 0x007C
	uint8_t Reserved; // 0x007D
	DIDR0_TypeDef didr0; // 0x007E
} Atmega324AnalogToDigitalConverter_TypeDef;

// Boot loader (BOOT_LOAD)
typedef volatile struct {
	SPMCSR_TypeDef spmcsr; // 0x0057
} Atmega324BootLoader_TypeDef;

// CPU Register (CPU)
typedef volatile struct {
	U_byte gpior0; // 0x003E
	uint8_t Reserved1[11]; // (0x004A - 0x003E) - 1
	U_byte gpior1; // 0x004A
	U_byte gpior2; // 0x004B
	uint8_t Reserved2[7]; // (0x0053 - 0x004B) - 1
	SMCR_TypeDef smcr; // 0x0053
	MCUSR_TypeDef mcusr; // 0x0054
	MCUCR_TypeDef mcucr; // 0x0055
	uint8_t Reserved3[7]; // (0x005D - 0x0055) - 1
	U_word sp; // 0x005D 0x005E
	SREG_TypeDef sreg; // 0x005F
	uint8_t Reserved4; // (0x0061 - 0x005F) - 1
	CLKPR_TypeDef clkpr; // 0x0061
	uint8_t Reserved5[2]; // (0x0064 - 0x0061) - 1
	PRR_TypeDef prr0; // 0x0064
	uint8_t Reserved6; // (0x0066 - 0x0064) - 1
	U_byte osccal; // 0x0066
} Atmega324CPURegister_TypeDef;

// EEPROM (EEPROM)
typedef volatile struct {
	EECR_TypeDef eecr; // 0x003F
	U_byte eedr; // 0x0040
	U_word eear; // 0x0041 0x0042
} Atmega324Eeprom_TypeDef;

// External Interrupts (EXINT)
typedef volatile struct {
	PCIFR_TypeDef pcifr; // 0x003B
	EIFR_TypeDef eifr; // 0x003C
	EIMSK_TypeDef eimsk; // 0x003D
	uint8_t Reserved1[42]; // (0x0068 - 0x003D) - 1
	PCICR_TypeDef pcicr; // 0x0068
	EICRA_TypeDef eicra; // 0x0069
	uint8_t Reserved2; // (0x006B - 0x0069) - 1
	PCMSK0_TypeDef pcmsk0; // 0x006B
	PCMSK1_TypeDef pcmsk1; // 0x006C
	PCMSK2_TypeDef pcmsk2; // 0x006D
	uint8_t Reserved3[5]; // (0x0073 - 0x006D) - 1
	PCMSK3_TypeDef pcmsk3; // 0x0073
} Atmega324ExternalInterrupts_TypeDef;

// I/O Port (PORTA)
typedef volatile struct {
	U_byte pin; // 0x0020
	U_byte ddr; // 0x0021
	U_byte port; // 0x0022
} GPIOA_TypeDef;

// I/O Port (PORTB)
typedef volatile struct {
	U_byte pin; // 0x0023
	U_byte ddr; // 0x0024
	U_byte port; // 0x0025
} GPIOB_TypeDef;

// I/O Port (PORTC)
typedef volatile struct {
	U_byte pin; // 0x0026
	U_byte ddr; // 0x0027
	U_byte port; // 0x0028
} GPIOC_TypeDef;

// I/O Port (PORTD)
typedef volatile struct {
	U_byte pin; // 0x0029
	U_byte ddr; // 0x002A
	U_byte port; // 0x002B
} GPIOD_TypeDef;

// JTAG Interface (JTAG)
typedef volatile struct {
	U_byte ocdr; // 0x0051
	uint8_t Reserved1[2]; // (0x0054 - 0x0051) - 1
	MCUSR_TypeDef mcusr; // 0x0054
	MCUCR_TypeDef mcucr; // 0x0055
} Atmega324JtagInterface_TypeDef;

// Serial Peripheral Interface (SPI)
typedef volatile struct {
	SPCR_TypeDef spcr0; // 0x004C
	SPSR_TypeDef spsr0; // 0x004D
	U_byte spdr0; // 0x004E
} Atmega324SerialPeripherialInterface_TypeDef;

// Timer/Counter, 16-bit (TC1)
typedef volatile struct {
	TIFR1_TypeDef tifr1; // 0x0036
	uint8_t Reserved1[56]; // (0x006F - 0x0036) - 1
	TIMSK1_TypeDef timsk1; // 0x006F
	uint8_t Reserved2[16]; // (0x0080 - 0x006F) - 1
	TCCR1A_TypeDef tccr1a; // 0x0080
	TCCR1B_TypeDef tccr1b; // 0x0081
	TCCR1C_TypeDef tccr1c; // 0x0082
	uint8_t Reserved3; // (0x0084 - 0x0082) - 1
	U_word tcnt1; // 0x0084 0x0085
	U_word icr1; // 0x0086 0x0087
	U_word ocr1a; // 0x0088 0x0089
	U_word ocr1b; // 0x008A 0x008B
} Atmega324TimerCounter1_TypeDef;

// Timer/Counter, 8-bit (TC0)
typedef volatile struct {
	TIFR0_TypeDef tifr0; // 0x0035
	uint8_t Reserved1[13]; // (0x0043 - 0x0035) - 1
	GTCCR_TypeDef gtccr; // 0x0043
	TCCR0A_TypeDef tccr0a; // 0x0044
	TCCR0B_TypeDef tccr0b; // 0x0045
	U_byte tcnt0; // 0x0046
	U_byte ocr0a; // 0x0047
	U_byte ocr0b; // 0x0048
	uint8_t Reserved2[37]; // (0x006E - 0x0048) - 1
	TIMSK0_TypeDef timsk0; // 0x006E
} Atmega324TimerCounter0_TypeDef;

// Timer/Counter, 8-bit Async (TC2)
typedef volatile struct {
	TIFR2_TypeDef tifr2; // 0x0037
	uint8_t Reserved1[11]; // (0x0043 - 0x0037) - 1
	GTCCR_TypeDef gtccr; // 0x0043
	uint8_t Reserved2[26]; // (0x0070 - 0x0043) - 1
	TIMSK2_TypeDef timsk2; // 0x0070
	uint8_t Reserved3[63]; // (0x00B0 - 0x0070) - 1
	TCCR2A_TypeDef tccr2a; // 0x00B0
	TCCR2B_TypeDef tccr2b; // 0x00B1
	U_byte tcnt2; // 0x00B2
	U_byte ocr2a; // 0x00B3
	U_byte ocr2b; // 0x00B4
	uint8_t Reserved4; // (0x00B6 - 0x00B4) - 1
	ASSR_TypeDef assr; // 0x00B6
} Atmega324TimerCounter2_TypeDef;

// Timer/Counter, 16-bit (TC3)
typedef volatile struct {
	TIFR3_TypeDef tifr3; // 0x0038
	uint8_t Reserved1[54]; // (0x006F - 0x0038) - 1
	TIMSK3_TypeDef timsk3; // 0x006F
	TCCR3A_TypeDef tccr3a; // 0x0080
	TCCR3B_TypeDef tccr3b; // 0x0081
	TCCR3C_TypeDef tccr3c; // 0x0082
	uint8_t Reserved2; // (0x0084 - 0x0082) - 1
	U_word tcnt3; // 0x0084 0x0085
	U_word icr3; // 0x0086 0x0087
	U_word ocr3a; // 0x0088 0x0089
	U_word ocr3b; // 0x008A 0x008B
} Atmega324TimerCounter3_TypeDef;

// Two Wire Serial Interface (TWI)
typedef volatile struct {
	U_byte twbr; // 0x00B8
	TWSR_TypeDef twsr; // 0x00B9
	TWAR_TypeDef twar; // 0x00BA
	U_byte twdr; // 0x00BB
	TWCR_TypeDef twcr; // 0x00BC
	TWAMR_TypeDef twamr; // 0x00BD
} Atmega324TwoWireSerialInterface_TypeDef;

// USART (USART0)
typedef volatile struct {
	UCSR0A_TypeDef ucsr0a; // 0x00C0
	UCSR0B_TypeDef ucsr0b; // 0x00C1
	UCSR0C_TypeDef ucsr0c; // 0x00C2
	uint8_t Reserved1; // (0x00C4 - 0x00C2) - 1
	U_word ubrr0; // 0x00C4–0x00C5 (UBRR0H: 0x00C4, UBRR0L: 0x00C5)
	U_byte udr0; // 0x00C6
} Atmega324Usart0_TypeDef;

// USART (USART1)
typedef volatile struct {
	UCSR1A_TypeDef ucsr1a; // 0x00C8
	UCSR1B_TypeDef ucsr1b; // 0x00C9
	UCSR1C_TypeDef ucsr1c; // 0x00CA
	uint8_t Reserved1; // (0x00CC - 0x00CA) - 1
	U_word ubrr1; // 0x00CC–0x00CD (UBRR1H: 0x00CC, UBRR1L: 0x00CD)
	U_byte udr1; // 0x00CE
} Atmega324Usart1_TypeDef;

// Watchdog Timer (WDT)
typedef volatile struct {
	WDTCSR_TypeDef wdtcsr; // 0x0060
} Atmega324WatchdogTimer_TypeDef;

/*******************************************************************/
/********************** MAIN HARDWARE LAYER ************************/
/*******************************************************************/
typedef struct {
	// Indirect Address Register
	GPIAR_TypeDef* const gpiar;
	// Analog Comparator (AC)
	Atmega324AnalogComparator_TypeDef* const ac;
	// Analog to Digital Converter (ADC)
	Atmega324AnalogToDigitalConverter_TypeDef* const adc;
	// Boot loader (BOOT_LOAD)
	Atmega324BootLoader_TypeDef* const bootload;
	// CPU Register (CPU)
	Atmega324CPURegister_TypeDef* const cpu;
	// EEPROM (EEPROM)
	Atmega324Eeprom_TypeDef* const eeprom;
	// External Interrupts (EXINT)
	Atmega324ExternalInterrupts_TypeDef* const exint;
	// I/O Port (PORTA)
	GPIOA_TypeDef* const gpioa;
	// I/O Port (PORTB)
	GPIOB_TypeDef* const gpiob;
	// I/O Port (PORTC)
	GPIOC_TypeDef* const gpioc;
	// I/O Port (PORTD)
	GPIOD_TypeDef* const gpiod;
	// JTAG Interface (JTAG)
	Atmega324JtagInterface_TypeDef* const jtag;
	// Serial Peripheral Interface (SPI)
	Atmega324SerialPeripherialInterface_TypeDef* const spi;
	// Timer/Counter, 16-bit (TC1)
	Atmega324TimerCounter1_TypeDef* const tc1;
	// Timer/Counter, 8-bit A sync (TC0)
	Atmega324TimerCounter0_TypeDef* const tc0;
	// Timer/Counter, 8-bit (TC2)
	Atmega324TimerCounter2_TypeDef* const tc2;
	// Timer/Counter, 16-bit (TC3)
	Atmega324TimerCounter3_TypeDef* const tc3;
	// Two Wire Serial Interface (TWI)
	Atmega324TwoWireSerialInterface_TypeDef* const twi;
	// USART (USART0)
	Atmega324Usart0_TypeDef* const usart0;
	// USART (USART1)
	Atmega324Usart1_TypeDef* const usart1;
	// Watchdog Timer (WDT)
	Atmega324WatchdogTimer_TypeDef* const wdt;
} dev_atmega324;

dev_atmega324* dev(void);

/*********************************************************************/
/*************** Procedure and Function declaration ******************/
/*********************************************************************/
uint16_t readHLbyte(U_word reg);
uint16_t readLHbyte(U_word reg);
U_word writeHLbyte(uint16_t val);
U_word writeLHbyte(uint16_t val);
uint16_t swapbyte(uint16_t num);

/*********************************************************************/
/*************** Procedure and Function declaration ******************/
/*********************************************************************/
uint16_t BAUDRATEnormal(uint32_t BAUD);
uint16_t BAUDRATEdouble(uint32_t BAUD);
uint16_t BAUDRATEsynchronous(uint32_t BAUD);

/*********************************************************************/
/*************** Procedure and Function declaration ******************/
/*********************************************************************/
void set_reg(volatile uint8_t* reg, uint8_t hbits);
void clear_reg(volatile uint8_t* reg, uint8_t hbits);
uint8_t get_reg_Msk_Pos(uint8_t reg, uint8_t Msk, uint8_t Pos);
void write_reg_Msk_Pos(volatile uint8_t* reg, uint8_t Msk, uint8_t Pos, uint8_t data);
void set_reg_Msk_Pos(volatile uint8_t* reg, uint8_t Msk, uint8_t Pos, uint8_t data);
uint8_t get_reg_Msk(uint8_t reg, uint8_t Msk);
void write_reg_Msk(volatile uint8_t* reg, uint8_t Msk, uint8_t data);
void set_reg_Msk(volatile uint8_t* reg, uint8_t Msk, uint8_t data);
uint8_t get_reg_block(uint8_t reg, uint8_t size_block, uint8_t Pos);
void write_reg_block(volatile uint8_t* reg, uint8_t size_block, uint8_t Pos, uint8_t data);
void set_reg_block(volatile uint8_t* reg, uint8_t size_block, uint8_t Pos, uint8_t data);
uint8_t get_bit_block(volatile uint8_t* reg, uint8_t size_block, uint8_t Pos);
void set_bit_block(volatile uint8_t* reg, uint8_t size_block, uint8_t Pos, uint8_t data);
// --- Generic helpers ---
uint8_t reg_get(uint8_t reg, uint8_t mask);
void reg_set(volatile uint8_t *reg, uint8_t mask, uint8_t data);

/*********************************************************************/
/*************** Procedure and Function declaration ******************/
/*********************************************************************/
int isPtrNull(void* ptr);
int isCharPtrFlush(void* ptr);

#endif
/*** EOF ***/

