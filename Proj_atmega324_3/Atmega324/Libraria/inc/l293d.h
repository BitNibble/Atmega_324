/**********************************************************************
	L293D
Author:   <sergio.salazar.santos@gmail.com>
License:  GNU General Public License
Hardware: ALL
Date:     12082025
**********************************************************************/
#ifndef L293D_H
	#define L293D_H

#include <inttypes.h>

/*** Constant and Macro ***/
#if defined (STM32F4)
    #define IO_var uint32_t
#else
    #define IO_var uint8_t
#endif

/*** Parameters ***/
typedef struct {
    volatile IO_var *DDR;
    volatile IO_var *PORT;
    uint8_t pin1;
    uint8_t pin2;
    uint8_t en_pin;
} L293D_Parameter;

/*** Handler ***/
typedef struct {
    L293D_Parameter par;
	void (*enable)(L293D_Parameter *par);
	void (*disable)(L293D_Parameter *par);
	void (*forward)(L293D_Parameter *par);
	void (*reverse)(L293D_Parameter *par);
	void (*stop)(L293D_Parameter *par);
	void (*pwm_forward)(L293D_Parameter *par); // setup timer output mode and dir
	void (*pwm_reverse)(L293D_Parameter *par); // setup timer output mode and dir
	void (*pwm_stop)(L293D_Parameter *par); // disable timer output mode and ground outputs
} L293D_Handler;

L293D_Handler l293d_enable(volatile IO_var *ddr, volatile IO_var *port, uint8_t pin1, uint8_t pin2, uint8_t en_pin);

#endif

/*** EOF ***/
