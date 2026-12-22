/************************************************************************
    ATMEGA324_ANALOG (Interrupt-Driven Multi-Channel Oversampled ADC)
Author:   <sergio.salazar.santos@gmail.com>
License:  GNU General Public License
Hardware: ATmega324A / ATmega324P / ATmega324PA
Date:     21/12/2026
************************************************************************/
#ifndef ATMEGA324_ANALOG_H
#define ATMEGA324_ANALOG_H

/*** Compiler ***/
#if (__GNUC__ * 100 + __GNUC_MINOR__) < 304
	#error "This library requires AVR-GCC 3.4 or later, update to newer AVR-GCC compiler !"
#endif

/*** Library ***/
#include "atmega324a.h"

/*** Constant & Macro ***/
#if !defined(__AVR_ATmega324A__) && !defined(__AVR_ATmega324P__) && !defined(__AVR_ATmega324PA__)
	#error "Not ATmega324A / ATmega324P / ATmega324PA"
#endif

#ifndef GLOBAL_INTERRUPT_ENABLE
	#define GLOBAL_INTERRUPT_ENABLE 7
#endif

#define MAX_CHANNEL       8   // ADC0..ADC7 (plus differential/1.1V bandgap 30 / GND 31)
#define ADC_NUMBER_SAMPLE 4   // 2^ADC_NUMBER_SAMPLE samples averaged per reading (0 to 4)
#define MUX_MASK          31

/*** Parameter ***/
typedef struct {
	uint8_t VREFF;
	uint8_t DIVISION_FACTOR;
} analog_parameter;

/*** Handler ***/
struct ANALOG {
	analog_parameter par;

	// V-table
	int (*read)(int selection);
	void (*disable)(void);
};
typedef struct ANALOG ANALOG;

void adc_enable(uint8_t Vreff, uint8_t Divfactor, int n_channel, ...);
ANALOG* adc(void);

#endif
/*** EOF ***/

