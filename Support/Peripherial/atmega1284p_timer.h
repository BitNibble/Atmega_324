/*************************************************************************
ATMEGA 1284P TIMER
Author:   <sergio.salazar.santos@gmail.com>
License:  GNU General Public License
Hardware: Atmega 1284P
Date:     12122026
*************************************************************************/
#ifndef ATMEGA1284P_TIMER_H_
#define ATMEGA1284P_TIMER_H_

#if (__GNUC__ * 100 + __GNUC_MINOR__) < 304
#error "This library requires AVR-GCC 3.4 or later, update to newer AVR-GCC compiler !"
#endif

/*** Library ***/
#include "atmega1284p.h"

/*** Constant & Macro ***/
/*** Interrupt sources 0 ***/
#define TIMER_COUNTER0A_COMPARE_MATCH_INTERRUPT TIMER0_COMPA_vect
#define TIMER_COUNTER0B_COMPARE_MATCH_INTERRUPT TIMER0_COMPB_vect
#define TIMER_COUNTER0_OVERFLOW_INTERRUPT TIMER0_OVF_vect
/*** Interrupt sources 1 ***/
#define TIMER_COUNTER1A_COMPARE_MATCH_INTERRUPT TIMER1_COMPA_vect
#define TIMER_COUNTER1B_COMPARE_MATCH_INTERRUPT TIMER1_COMPB_vect
#define TIMER_COUNTER1_CAPTURE_EVENT_INTERRUPT TIMER1_CAPT_vect
#define TIMER_COUNTER1_OVERFLOW_INTERRUPT TIMER1_OVF_vect
/*** Interrupt sources 2 ***/
#define TIMER_COUNTER2A_COMPARE_MATCH_INTERRUPT TIMER2_COMPA_vect
#define TIMER_COUNTER2B_COMPARE_MATCH_INTERRUPT TIMER2_COMPB_vect
#define TIMER_COUNTER2_OVERFLOW_INTERRUPT TIMER2_OVF_vect
/*** Interrupt sources 3 ***/
#define TIMER_COUNTER3A_COMPARE_MATCH_INTERRUPT TIMER3_COMPA_vect
#define TIMER_COUNTER3B_COMPARE_MATCH_INTERRUPT TIMER3_COMPB_vect
#define TIMER_COUNTER3_CAPTURE_EVENT_INTERRUPT TIMER3_CAPT_vect
#define TIMER_COUNTER3_OVERFLOW_INTERRUPT TIMER3_OVF_vect

/*** Parameter ***/
typedef struct {
	uint8_t wavegenmode;
	uint8_t interrupt;
} TIMER_PARAMETER;

/*** Callback ***/
typedef struct {
	void (*compA)(void);
	void (*compB)(void);
	void (*ovf)(void);
	void (*capt)(void);
} TIMER_CALLBACK;

/*** Run V-Tables ***/
typedef struct {
	void (*compoutmodeA)(uint8_t par_compoutmode);
	void (*compoutmodeB)(uint8_t par_compoutmode);
	void (*compareA)(uint8_t par_compare);
	void (*compareB)(uint8_t par_compare);
	void (*start)(uint16_t par_prescaler);
	void (*stop)(void);
} TIMER8_RUN;

typedef struct {
	void (*compoutmodeA)(uint8_t par_compoutmode);
	void (*compoutmodeB)(uint8_t par_compoutmode);
	void (*compareA)(uint16_t par_compare);
	void (*compareB)(uint16_t par_compare);
	void (*start)(uint16_t par_prescaler);
	void (*stop)(void);
} TIMER16_RUN;

/*** Singleton Handlers ***/
typedef const struct {
	void (*init)(TIMER_PARAMETER *par);
	TIMER_CALLBACK *callback;
	TIMER_PARAMETER *par;
	const TIMER8_RUN *const run;
} TIMER_COUNTER0;

typedef const struct {
	void (*init)(TIMER_PARAMETER *par);
	TIMER_CALLBACK *callback;
	TIMER_PARAMETER *par;
	const TIMER16_RUN *const run;
} TIMER_COUNTER1;

typedef const struct {
	void (*init)(TIMER_PARAMETER *par);
	TIMER_CALLBACK *callback;
	TIMER_PARAMETER *par;
	const TIMER8_RUN *const run;
} TIMER_COUNTER2;

typedef const struct {
	void (*init)(TIMER_PARAMETER *par);
	TIMER_CALLBACK *callback;
	TIMER_PARAMETER *par;
	const TIMER16_RUN *const run;
} TIMER_COUNTER3;

TIMER_COUNTER0* tc0(void);
TIMER_COUNTER1* tc1(void);
TIMER_COUNTER2* tc2(void);
TIMER_COUNTER3* tc3(void);

#endif
/*** EOF ***/

