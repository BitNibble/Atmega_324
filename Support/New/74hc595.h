/************************************************************************
    74HC595
Author:   <sergio.salazar.santos@gmail.com>
License:  GNU General Public License
Hardware: Atmega324A
Date:     10/12/2026
************************************************************************/
#ifndef _74HC595_H_
	#define _74HC595_H_

/*** Library ***/
#include "atmega324a.h"

/*** Parameter ***/
typedef struct {
	uint8_t data_mask;
	uint8_t clk_mask;
	uint8_t out_mask;
	Atmega324A_GpioRegister* gpio;
} hc595_parameter;

/*** V-Table (Shared in Flash) ***/
typedef const struct {
	void (*shift_bit)(hc595_parameter* par, uint8_t state);
	void (*shift_ibyte)(hc595_parameter* par, uint8_t byte);
	void (*shift_byte)(hc595_parameter* par, uint8_t byte);
	void (*ibyte)(hc595_parameter* par, uint8_t byte);
	void (*byte)(hc595_parameter* par, uint8_t byte);
	void (*out)(hc595_parameter* par);
} hc595_run;

/*** Handler ***/
typedef struct {
	hc595_parameter par;
	hc595_run* run;
} HC595_Handle;

HC595_Handle hc595_enable(Atmega324A_GpioRegister* gpio, uint8_t datapin, uint8_t clkpin, uint8_t outpin);

#endif
/*** EOF ***/

