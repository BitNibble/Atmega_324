/**********************************************************************
    ROTARY_ENCODER (KY-040 / EC11 Rotary Encoder + Push-Button via EXPLODE)
Author:   <sergio.salazar.santos@gmail.com>
License:  GNU General Public License
Hardware: Atmega324A
Date:     10/12/2026
**********************************************************************/
/*** Library ***/
#include "rotary_encoder.h"

/*** Procedure & Function Declaration ***/
static void ROTARY_update(rotary_encoder_par* par);
static int32_t ROTARY_read(rotary_encoder_par* par);
static void ROTARY_set_value(rotary_encoder_par* par, int32_t val);
static void ROTARY_set_limits(rotary_encoder_par* par, uint8_t enable, int32_t min_val, int32_t max_val);
static uint8_t ROTARY_button_pressed(rotary_encoder_par* par);
static uint8_t ROTARY_button_held(rotary_encoder_par* par);

/*** Shared V-Table ***/
static rotary_encoder_run run_setup = {
    .update         = ROTARY_update,
    .read           = ROTARY_read,
    .set_value      = ROTARY_set_value,
    .set_limits     = ROTARY_set_limits,
    .button_pressed = ROTARY_button_pressed,
    .button_held    = ROTARY_button_held
};

/*** Constructor ***/
ROTARY_ENCODER_Handle rotary_encoder_enable(
    Atmega324A_GpioRegister* gpio,
    uint8_t clk_bit,
    uint8_t dt_bit,
    uint8_t sw_bit
)
{
    uint8_t c_m = (uint8_t)(1U << (clk_bit & 0x07));
    uint8_t d_m = (uint8_t)(1U << (dt_bit  & 0x07));
    uint8_t s_m = (sw_bit < 8U) ? (uint8_t)(1U << sw_bit) : 0U;

    // Inputs with internal pull-ups enabled
    gpio->ddr.var  &= ~(c_m | d_m | s_m);
    gpio->port.var |=  (c_m | d_m | s_m);

    ROTARY_ENCODER_Handle setup = {
        .par = {
            .edge         = EXPLODE_enable(),
            .gpio         = gpio,
            .clk_mask     = c_m,
            .dt_mask      = d_m,
            .sw_mask      = s_m,
            .value        = 0L,
            .sw_flag      = 0U,
            .clamp_enable = 0U,
            .min_val      = 0L,
            .max_val      = 0L
        },
        .run = &run_setup
    };

    setup.par.edge.run->update(&setup.par.edge.par, gpio->pin.var);
    return setup;
}

/*** Procedure & Function Definition ***/
static void ROTARY_update(rotary_encoder_par* par)
{
    uint8_t pins = par->gpio->pin.var;
    par->edge.run->update(&par->edge.par, pins);

    // Falling edge on CLK (detent click): sample DT for CW (+1) or CCW (-1)
    if(par->edge.par.HL & par->clk_mask){
        int32_t next = (pins & par->dt_mask) ? (par->value + 1L) : (par->value - 1L);
        if(par->clamp_enable){
            if(next < par->min_val) next = par->min_val;
            if(next > par->max_val) next = par->max_val;
        }
        par->value = next;
    }

    // Falling edge on active-low push-button SW
    if(par->sw_mask && (par->edge.par.HL & par->sw_mask)){
        par->sw_flag = 1U;
    }
}

static int32_t ROTARY_read(rotary_encoder_par* par)
{
    int32_t val;
    ATOMIC_BLOCK(ATOMIC_RESTORESTATE) { val = par->value; }
    return val;
}

static void ROTARY_set_value(rotary_encoder_par* par, int32_t val)
{
    ATOMIC_BLOCK(ATOMIC_RESTORESTATE) { par->value = val; }
}

static void ROTARY_set_limits(rotary_encoder_par* par, uint8_t enable, int32_t min_val, int32_t max_val)
{
    ATOMIC_BLOCK(ATOMIC_RESTORESTATE)
    {
        par->clamp_enable = enable ? 1U : 0U;
        par->min_val      = min_val;
        par->max_val      = max_val;
        if(par->clamp_enable){
            if(par->value < min_val) par->value = min_val;
            if(par->value > max_val) par->value = max_val;
        }
    }
}

static uint8_t ROTARY_button_pressed(rotary_encoder_par* par)
{
    uint8_t flag;
    ATOMIC_BLOCK(ATOMIC_RESTORESTATE) { flag = par->sw_flag; par->sw_flag = 0U; }
    return flag;
}

static uint8_t ROTARY_button_held(rotary_encoder_par* par)
{
    return (par->sw_mask && !(par->gpio->pin.var & par->sw_mask)) ? 1U : 0U;
}

/*** EOF ***/

