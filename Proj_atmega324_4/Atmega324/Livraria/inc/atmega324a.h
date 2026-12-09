/********************************************************************
	ATMEGA 324A
Author:   <sergio.salazar.santos@gmail.com>
License:  GNU General Public License
Hardware: Atmega 324A (Compatible with 164A/324A/644A/1284)
Date:	  08122026
********************************************************************/
#ifndef _ATMEGA324A_H_
	#define _ATMEGA324A_H_

 /*** Compiler ***/
#if (__GNUC__ * 100 + __GNUC_MINOR__) < 304
	#error "This library requires AVR-GCC 3.4 or later, update to newer AVR-GCC compiler !"
#endif

/*** Working Frequency ***/
#ifndef F_CPU
	#define F_CPU 8000000UL
#endif

/*** Library ***/
#include <avr/io.h>
#include "atmega324a_instance.h"
#include <avr/boot.h>
#include <avr/fuse.h>
#include <avr/wdt.h>
#include <avr/eeprom.h>
#include <avr/pgmspace.h>
#include <avr/sleep.h>
#include <avr/interrupt.h>
#include <util/atomic.h>
#include <util/delay.h>

/*** Constant & Macro ***/
#define SRAMSTART 0x0100
#define SRAMEND 0x08FF
#define ZERO 0
#define ONE 1UL
#define TWO 2UL
#define NIBBLE_BITS 4UL
#define BYTE_BITS 8UL
#define WORD_BITS 16UL
#define DWORD_BITS 32UL
#define QWORD_BITS 64UL
// Macros for common operations
#ifndef SET_REG
	#define SET_REG(REG, HBITS)		(REG |= HBITS)
#endif
#ifndef CLEAR_REG
	#define CLEAR_REG(REG, HBITS)	(REG &= ~HBITS)
#endif
#ifndef READ_BIT
	#define READ_BIT(REG, BIT)		((REG >> BIT) & 1)
#endif
#ifndef TOGGLE_REG
	#define TOGGLE_REG(REG, HBITS)	(REG ^= HBITS)
#endif

/*******************************************************************/
/********************** MAIN HARDWARE LAYER ************************/
/*******************************************************************/
typedef struct {
	// Indirect Address Register
	Atmega324A_GPIAR* const gpiar;
	// Analog Comparator (AC)
	Atmega324A_AnalogComparator* const ac;
	// Analog to Digital Converter (ADC)
	Atmega324A_AnalogToDigitalConverter* const adc;
	// Boot loader (BOOT_LOAD)
	Atmega324A_BootLoader* const bootload;
	// CPU Register (CPU)
	Atmega324A_CPURegister* const cpu;
	// EEPROM (EEPROM)
	Atmega324A_Eeprom* const eeprom;
	// External Interrupts (EXINT)
	Atmega324A_ExternalInterrupt* const exint;
	// I/O Port (PORTA)
	Atmega324A_PORTA* const gpioa;
	// I/O Port (PORTB)
	Atmega324A_PORTB* const gpiob;
	// I/O Port (PORTC)
	Atmega324A_PORTC* const gpioc;
	// I/O Port (PORTD)
	Atmega324A_PORTD* const gpiod;
	// JTAG Interface (JTAG)
	Atmega324A_JtagInterface* const jtag;
	// Other Registers (MISC)
	Atmega324A_OtherRegister* const misc;
	// Serial Peripheral Interface (SPI)
	Atmega324A_SerialPeripheralInterface* const spi;
	// Timer/Counter, 16-bit (TC1)
	Atmega324A_TimerCounter1* const tc1;
	// Timer/Counter, 8-bit A sync (TC2)
	Atmega324A_TimerCounter2* const tc2;
	// Timer/Counter, 8-bit (TC0)
	Atmega324A_TimerCounter0* const tc0;
	// Two Wire Serial Interface (TWI)
	Atmega324A_TwoWireSerialInterface* const twi;
	// USART (USART0)
	Atmega324A_Usart0* const usart0;
	// USART (USART1)
	Atmega324A_Usart1* const usart1;
	// Watchdog Timer (WDT)
	Atmega324A_WatchdogTimer* const wdt;
} dev_atmega324a;

dev_atmega324a* dev(void);

/*******************************************************************/
/**************** Procedure and Function declaration ***************/
/*******************************************************************/
uint16_t readHLbyte(U_word reg);
uint16_t readLHbyte(U_word reg);
U_word writeHLbyte(uint16_t val);
U_word writeLHbyte(uint16_t val);
uint16_t swapbyte(uint16_t num);

/*******************************************************************/
/**************** Procedure and Function declaration ***************/
/*******************************************************************/
uint16_t BAUDRATEnormal(uint32_t BAUD);
uint16_t BAUDRATEdouble(uint32_t BAUD);
uint16_t BAUDRATEsynchronous(uint32_t BAUD);
void ClockPrescalerSelect(volatile uint8_t prescaler);
void MoveInterruptsToBoot(void);

/*******************************************************************/
/**************** Procedure and Function declaration ***************/
/*******************************************************************/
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
/*** NULL Check ***/
int isPtrNull(void* ptr);
int isCharPtrFlush(void* ptr);
/*** Miscellaneous***/
void increment(uint16_t* value, uint16_t min, uint16_t max);
uint8_t toggle(uint8_t n);
/*** Fall Threw Delay ***/
int ftdelayCycles(uint8_t lock_ID, unsigned int n_cycle, void (*init)(void), void (*term)(void));
void ftdelayReset(uint8_t ID);
void ftdelayTerm(uint8_t ID);

#endif
/*** EOF ***/

