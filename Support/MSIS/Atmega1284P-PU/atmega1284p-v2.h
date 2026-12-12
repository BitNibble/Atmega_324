/********************************************************************
	ATMEGA 1284P MSIS
Author:   <sergio.salazar.santos@gmail.com>
License:  GNU General Public License
Hardware: Atmega 1284P (Compatible with 164A/324A/644A/1284P)
Date:	  12122026
********************************************************************/
#ifndef _ATMEGA1284P_H_
	#define _ATMEGA1284P_H_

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
#include "atmega1284p_instance.h"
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
#define SRAMEND 0x40FF
#define E2END_1284P 0x0FFF
#define FLASHEND_1284P 0x1FFFFUL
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
typedef const struct {
	// Indirect Address Register
	Atmega1284P_GPIAR* const gpiar;
	// Analog Comparator (AC)
	Atmega1284P_AnalogComparator* const ac;
	// Analog to Digital Converter (ADC)
	Atmega1284P_AnalogToDigitalConverter* const adc;
	// Boot loader (BOOT_LOAD)
	Atmega1284P_BootLoader* const bootload;
	// CPU Register (CPU)
	Atmega1284P_CPURegister* const cpu;
	// EEPROM (EEPROM)
	Atmega1284P_Eeprom* const eeprom;
	// External Interrupts (EXINT)
	Atmega1284P_ExternalInterrupt* const exint;
	// I/O Port (PORTA)
	Atmega1284P_PORTA* const gpioa;
	// I/O Port (PORTB)
	Atmega1284P_PORTB* const gpiob;
	// I/O Port (PORTC)
	Atmega1284P_PORTC* const gpioc;
	// I/O Port (PORTD)
	Atmega1284P_PORTD* const gpiod;
	// JTAG Interface (JTAG)
	Atmega1284P_JtagInterface* const jtag;
	// Other Registers (MISC)
	Atmega1284P_OtherRegister* const misc;
	// Serial Peripheral Interface (SPI)
	Atmega1284P_SerialPeripheralInterface* const spi;
	// Timer/Counter, 16-bit (TC1)
	Atmega1284P_TimerCounter1* const tc1;
	// Timer/Counter, 8-bit A sync (TC2)
	Atmega1284P_TimerCounter2* const tc2;
	// Timer/Counter, 8-bit (TC0)
	Atmega1284P_TimerCounter0* const tc0;
	// Timer/Counter, 16-bit (TC3)
	Atmega1284P_TimerCounter3* const tc3;
	// Two Wire Serial Interface (TWI)
	Atmega1284P_TwoWireSerialInterface* const twi;
	// USART (USART0)
	Atmega1284P_Usart0* const usart0;
	// USART (USART1)
	Atmega1284P_Usart1* const usart1;
	// Watchdog Timer (WDT)
	Atmega1284P_WatchdogTimer* const wdt;
} dev_atmega1284p;

dev_atmega1284p* dev(void);

/*******************************************************************/
/**************** Procedure and Function declaration ***************/
/*******************************************************************/
uint16_t readHLbyte(U_dbyte reg);
uint16_t readLHbyte(U_dbyte reg);
U_dbyte writeHLbyte(uint16_t val);
U_dbyte writeLHbyte(uint16_t val);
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
/********* Extended Memory Access (EEPROM 4KB & Flash 128KB) *******/
/*******************************************************************/
// RAMPZ Control (24-bit Flash Z-pointer page select)
void setRampZ(uint8_t page);
uint8_t getRampZ(void);
uint8_t readFlashByteFar(uint32_t addr);
uint16_t readFlashWordFar(uint32_t addr);
void readFlashBlockFar(uint32_t addr, uint8_t* buf, uint16_t len);

// Direct Register EEPROM Access (Full 4 KB: 0x0000 - 0x0FFF)
uint8_t eepromReadByte(uint16_t addr);
void eepromWriteByte(uint16_t addr, uint8_t data);
void eepromUpdateByte(uint16_t addr, uint8_t data);
uint16_t eepromReadWord(uint16_t addr);
void eepromWriteWord(uint16_t addr, uint16_t data);
void eepromReadBlock(uint16_t addr, uint8_t* buf, uint16_t len);
void eepromWriteBlock(uint16_t addr, const uint8_t* buf, uint16_t len);

/*******************************************************************/
/**************** Procedure and Function declaration ***************/
/*******************************************************************/
uint8_t _block_pos(uint8_t size_block, uint8_t block_n);
uint8_t _mask(uint8_t var, uint8_t Msk);
uint8_t _set_bit(uint8_t var, uint8_t Msk);
uint8_t _clear_bit(uint8_t var, uint8_t Msk);
uint8_t get_field(uint8_t reg, uint8_t Msk, uint8_t Pos);
void write_field(volatile uint8_t* reg, uint8_t Msk, uint8_t Pos, uint8_t data);
void write_encoded(volatile uint8_t* reg, uint8_t Msk, uint8_t ShiftedData);
uint8_t get_block(uint8_t reg, uint8_t size_block, uint8_t Pos);
void write_block(volatile uint8_t* reg, uint8_t size_block, uint8_t Pos, uint8_t data);
uint8_t get_bit_block(volatile uint8_t* reg, uint8_t size_block, uint8_t Pos);
void write_bit_block(volatile uint8_t* reg, uint8_t size_block, uint8_t Pos, uint8_t data);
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
