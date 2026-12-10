/**********************************************************************
    ENCODER (EXPLODE-Powered A/B + Origin Z Incremental Encoder)
Author:   <sergio.salazar.santos@gmail.com>
License:  GNU General Public License
Hardware: Atmega324A
Date:     10/12/2026
**********************************************************************/
/*** Library ***/
#include "encoder.h"

/*** Procedure & Function Declaration ***/
static void ENCODER_update(encoder_par* par);
static int32_t ENCODER_read(encoder_par* par);
static void ENCODER_reset(encoder_par* par);
static uint8_t ENCODER_origin(encoder_par* par);

/*** Shared V-Table ***/
static encoder_run run_setup = {
    .update = ENCODER_update,
    .read   = ENCODER_read,
    .reset  = ENCODER_reset,
    .origin = ENCODER_origin
};

/*** Constructor ***/
ENCODER_Handle encoder_enable(
    Atmega324A_GpioRegister* gpio,
    uint8_t a_bit,
    uint8_t b_bit,
    uint8_t z_bit,
    uint8_t auto_zero
)
{
    uint8_t a_m = (uint8_t)(1U << (a_bit & 0x07));
    uint8_t b_m = (uint8_t)(1U << (b_bit & 0x07));
    uint8_t z_m = (z_bit < 8U) ? (uint8_t)(1U << z_bit) : 0U;

    gpio->ddr.var  &= ~(a_m | b_m | z_m);
    gpio->port.var |=  (a_m | b_m | z_m);

    ENCODER_Handle setup = {
        .par = {
            .edge      = EXPLODE_enable(),
            .gpio      = gpio,
            .a_mask    = a_m,
            .b_mask    = b_m,
            .z_mask    = z_m,
            .auto_zero = auto_zero ? 1U : 0U,
            .position  = 0L,
            .z_latched = 0L,
            .z_flag    = 0U
        },
        .run = &run_setup
    };

    setup.par.edge.run->update(&setup.par.edge.par, gpio->pin.var);
    return setup;
}

/*** Procedure & Function Definition ***/
static void ENCODER_update(encoder_par* par)
{
    uint8_t pins = par->gpio->pin.var;
    par->edge.run->update(&par->edge.par, pins);

    // Rising edge on Channel A: check Channel B level for direction
    if(par->edge.par.LH & par->a_mask){
        if(pins & par->b_mask) par->position--;
        else                   par->position++;
    }

    // Rising edge on Origin (Z): latch position & optionally zero
    if(par->z_mask && (par->edge.par.LH & par->z_mask)){
        par->z_latched = par->position;
        par->z_flag    = 1U;
        if(par->auto_zero) par->position = 0L;
    }
}

static int32_t ENCODER_read(encoder_par* par)
{
    int32_t pos;
    ATOMIC_BLOCK(ATOMIC_RESTORESTATE) { pos = par->position; }
    return pos;
}

static void ENCODER_reset(encoder_par* par)
{
    ATOMIC_BLOCK(ATOMIC_RESTORESTATE) { par->position = 0L; par->z_flag = 0U; }
}

static uint8_t ENCODER_origin(encoder_par* par)
{
    uint8_t flag;
    ATOMIC_BLOCK(ATOMIC_RESTORESTATE) { flag = par->z_flag; par->z_flag = 0U; }
    return flag;
}

/*** EOF ***/

