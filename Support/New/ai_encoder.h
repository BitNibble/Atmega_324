/**********************************************************************
    ENCODER (EXPLODE-Powered A/B + Origin Z Incremental Encoder)
Author:   <sergio.salazar.santos@gmail.com>
License:  GNU General Public License
Hardware: Atmega324A
Date:     10/12/2026
**********************************************************************/
#ifndef _ENCODER_H_
	#define _ENCODER_H_

/*** Library ***/
#include "atmega324a.h"
#include "explode.h"

/*** Constant & Macro ***/
#define ENCODER_Z_UNUSED 0xFF

/*** Parameter (Per-Instance State) ***/
typedef struct {
    EXPLODE_Handle edge;
    Atmega324A_GpioRegister* gpio;
    uint8_t a_mask;
    uint8_t b_mask;
    uint8_t z_mask;
    uint8_t auto_zero;
    volatile int32_t position;
    volatile int32_t z_latched;
    volatile uint8_t z_flag;
} encoder_par;

/*** V-Table (Shared in Flash) ***/
typedef const struct {
    void (*update)(encoder_par* par);
    int32_t (*read)(encoder_par* par);
    void (*reset)(encoder_par* par);
    uint8_t (*origin)(encoder_par* par);
} encoder_run;

/*** Multi-Instance Handle ***/
typedef struct {
    encoder_par par;
    encoder_run* run;
} ENCODER_Handle;

ENCODER_Handle encoder_enable(
    Atmega324A_GpioRegister* gpio,
    uint8_t a_bit,
    uint8_t b_bit,
    uint8_t z_bit,
    uint8_t auto_zero
);

#endif
/*** EOF ***/

