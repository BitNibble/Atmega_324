/********************************************************************
ATMEGA 324A DEV
Author:   <sergio.salazar.santos@gmail.com>
License:  GNU General Public License
Hardware: Atmega 324A (Compatible with 164A/324A/644A/1284)
Date:     25122026 (updated)
********************************************************************/
#include "atmega324a_dev.h"

#if defined(_ATMEGA324A_INSTANCE_H_)

static const dev_atmega324a atmega324a_setup = {
	.gpiar    = (Atmega324A_GPIAR *)0x001A,
	.ac       = (Atmega324A_AnalogComparator *)0x0050,
	.adc      = (Atmega324A_AnalogToDigitalConverter *)0x0078,
	.bootload = (Atmega324A_BootLoader *)0x0057,
	.cpu      = (Atmega324A_CPURegister *)0x003E,
	.eeprom   = (Atmega324A_Eeprom *)0x003F,
	.exint    = (Atmega324A_ExternalInterrupt *)0x003B,
	.gpioa    = (Atmega324A_PORTA *)0x0020,
	.gpiob    = (Atmega324A_PORTB *)0x0023,
	.gpioc    = (Atmega324A_PORTC *)0x0026,
	.gpiod    = (Atmega324A_PORTD *)0x0029,
	.jtag     = (Atmega324A_JtagInterface *)0x0051,
	.misc     = (Atmega324A_OtherRegister *)0x0043,
	.spi      = (Atmega324A_SerialPeripheralInterface *)0x004C,
	.tc1      = (Atmega324A_TimerCounter1 *)0x0036,
	.tc2      = (Atmega324A_TimerCounter2 *)0x0037,
	.tc0      = (Atmega324A_TimerCounter0 *)0x0035,
	.twi      = (Atmega324A_TwoWireSerialInterface *)0x00B8,
	.usart0   = (Atmega324A_Usart0 *)0x00C0,
	.usart1   = (Atmega324A_Usart1 *)0x00C8,
	.wdt      = (Atmega324A_WatchdogTimer *)0x0060
};

const dev_atmega324a *dev(void) { return &atmega324a_setup; }

#endif

/*** EOF ***/

