/********************************************************************
ATMEGA 324A MSIS
Author:   <sergio.salazar.santos@gmail.com>
License:  GNU General Public License
Hardware: Atmega 324A (Compatible with 164A/324A/644A/1284)
Date:	  08122026
********************************************************************/
#ifndef _ATMEGA324A_DEV_H_
#define _ATMEGA324A_DEV_H_

/*** Compiler ***/
#if (__GNUC__ * 100 + __GNUC_MINOR__) < 304
#error "This library requires AVR-GCC 3.4 or later, update to newer AVR-GCC compiler !"
#endif

/*** Library ***/
#include "atmega324a_instance.h"

/*******************************************************************/
/********************** MAIN HARDWARE LAYER ************************/
/*******************************************************************/
typedef const struct {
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

#endif
/*** EOF ***/

