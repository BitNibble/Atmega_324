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

#include "atmega324_instance.h"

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
	// SREG
	SREG_TypeDef* const status;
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

