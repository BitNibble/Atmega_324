/********************************************************************
ATMEGA 324A DEV
Author:   <sergio.salazar.santos@gmail.com>
License:  GNU General Public License
Hardware: Atmega 324A (Compatible with 164A/324A/644A/1284)
Date:     25122026 (updated)
********************************************************************/
#ifndef _ATMEGA324A_DEV_H_
#define _ATMEGA324A_DEV_H_

#include "atmega324a_instance.h"

typedef struct {
	Atmega324A_GPIAR *gpiar;
	Atmega324A_AnalogComparator *ac;
	Atmega324A_AnalogToDigitalConverter *adc;
	Atmega324A_BootLoader *bootload;
	Atmega324A_CPURegister *cpu;
	Atmega324A_Eeprom *eeprom;
	Atmega324A_ExternalInterrupt *exint;
	Atmega324A_PORTA *gpioa;
	Atmega324A_PORTB *gpiob;
	Atmega324A_PORTC *gpioc;
	Atmega324A_PORTD *gpiod;
	Atmega324A_JtagInterface *jtag;
	Atmega324A_OtherRegister *misc;
	Atmega324A_SerialPeripheralInterface *spi;
	Atmega324A_TimerCounter1 *tc1;
	Atmega324A_TimerCounter2 *tc2;
	Atmega324A_TimerCounter0 *tc0;
	Atmega324A_TwoWireSerialInterface *twi;
	Atmega324A_Usart0 *usart0;
	Atmega324A_Usart1 *usart1;
	Atmega324A_WatchdogTimer *wdt;
} dev_atmega324a;

const dev_atmega324a *dev(void);

#endif
/*** EOF ***/

