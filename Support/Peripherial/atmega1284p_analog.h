/************************************************************************
ATMEGA 1284P ANALOG INPUT
Author:   <sergio.salazar.santos@gmail.com>
License:  GNU General Public License
Hardware: Atmega 1284P
Date:     12122026
************************************************************************/
#ifndef ATMEGA1284P_ANALOG_H_
#define ATMEGA1284P_ANALOG_H_

/*** Compiler ***/
#if (__GNUC__ * 100 + __GNUC_MINOR__) < 304
#error "This library requires AVR-GCC 3.4 or later, update to newer AVR-GCC compiler !"
#endif

/*** Library ***/
#include "atmega1284p.h"

/*** Constant & Macro ***/
#ifndef GLOBAL_INTERRUPT_ENABLE
#define GLOBAL_INTERRUPT_ENABLE 7
#endif
#define MAX_CHANNEL 8
#define ADC_NUMBER_SAMPLE 4 // 0 to 4 (2^4 = 16 samples averaged)
#define MUX_MASK 31
#define ANALOG_INTERRUPT ADC_vect

/*** Parameter ***/
typedef struct {
	uint8_t VREFF;
	uint8_t DIVISION_FACTOR;
	uint8_t n_channel;
	uint8_t channel[MAX_CHANNEL];
} ANALOG_PARAMETER;

/*** Callback ***/
typedef struct {
	void (*isr)(void);
} ANALOG_CALLBACK;

/*** Run V-Table ***/
typedef struct {
	uint16_t (*read)(uint8_t par_selection);
} ANALOG_RUN;

/*** Singleton Handler ***/
typedef const struct {
	void (*init)(ANALOG_PARAMETER *par);
	ANALOG_CALLBACK *callback;
	ANALOG_PARAMETER *par;
	const ANALOG_RUN *const run;
} ANALOG;

ANALOG* adc(void);

#endif
/*** EOF ***/

