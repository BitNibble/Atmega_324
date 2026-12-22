/********************************************************************
ATMEGA 324A
Author:   <sergio.salazar.santos@gmail.com>
License:  GNU General Public License
Hardware: Atmega 324A (Compatible with 164A/324A/644A/1284)
Update:	  08122026
********************************************************************/
#include "atmega324a_dev.h"

/*******************************************************************/
/********************** MAIN HARDWARE LAYER ************************/
/*******************************************************************/
#if defined(_ATMEGA324A_INSTANCE_H_)

static dev_atmega324a atmega324a_setup = {
	// Indirect Address Register
	.gpiar = (Atmega324A_GPIAR*) 0x001A,
	// Analog Comparator (AC)
	.ac = (Atmega324A_AnalogComparator*) 0x0050,
	// Analog to Digital Converter (ADC)
	.adc = (Atmega324A_AnalogToDigitalConverter*) 0x0078,
	// Boot loader (BOOT_LOAD)
	.bootload = (Atmega324A_BootLoader*) 0x0057,
	// CPU Register (CPU)
	.cpu = (Atmega324A_CPURegister*) 0x003E,
	// EEPROM (EEPROM)
	.eeprom = (Atmega324A_Eeprom*) 0x003F,
	// External Interrupts (EXINT)
	.exint = (Atmega324A_ExternalInterrupt*) 0x003B,
	// I/O Port (PORTA)
	.gpioa = (Atmega324A_PORTA*) 0x0020,
	// I/O Port (PORTB)
	.gpiob = (Atmega324A_PORTB*) 0x0023,
	// I/O Port (PORTC)
	.gpioc = (Atmega324A_PORTC*) 0x0026,
	// I/O Port (PORTD)
	.gpiod = (Atmega324A_PORTD*) 0x0029,
	// JTAG Interface (JTAG)
	.jtag = (Atmega324A_JtagInterface*) 0x0051,
	// Other Registers (MISC)
	.misc = (Atmega324A_OtherRegister*) 0x0043,
	// Serial Peripheral Interface (SPI)
	.spi = (Atmega324A_SerialPeripheralInterface*) 0x004C,
	// Timer/Counter, 16-bit (TC1)
	.tc1 = (Atmega324A_TimerCounter1*) 0x0036,
	// Timer/Counter, 8-bit A sync (TC2)
	.tc2 = (Atmega324A_TimerCounter2*) 0x0037,
	// Timer/Counter, 8-bit (TC0)
	.tc0 = (Atmega324A_TimerCounter0*) 0x0035,
	// Two Wire Serial Interface (TWI)
	.twi = (Atmega324A_TwoWireSerialInterface*) 0x00B8,
	// USART (USART0)
	.usart0 = (Atmega324A_Usart0*) 0x00C0,
	// USART (USART1)
	.usart1 = (Atmega324A_Usart1*) 0x00C8,
	// Watchdog Timer (WDT)
	.wdt = (Atmega324A_WatchdogTimer*) 0x0060
};

dev_atmega324a* dev(void){ return (dev_atmega324a*) &atmega324a_setup; }

#endif

/*** EOF ***/

