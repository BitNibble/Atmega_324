/**********************************************************************
    ROTARY_ENCODER (KY-040 / EC11 Rotary Encoder + Push-Button via EXPLODE)
Author:   <sergio.salazar.santos@gmail.com>
License:  GNU General Public License
Hardware: Atmega324A
Date:     10/12/2026
**********************************************************************/
#ifndef _ROTARY_ENCODER_H_
	#define _ROTARY_ENCODER_H_

/*** Library ***/
#include "atmega324a.h"
#include "explode.h"

/*** Constant & Macro ***/
#define ROTARY_SW_UNUSED 0xFF

/*** Parameters (Per-Instance State) ***/
typedef struct {
    EXPLODE_Handle edge;
    Atmega324A_GpioRegister* gpio;
    uint8_t clk_mask;          // Channel A (CLK)
    uint8_t dt_mask;           // Channel B (DT)
    uint8_t sw_mask;           // Push-button switch (SW, 0 if unused)

    volatile int32_t value;    // Current encoder step position
    volatile uint8_t sw_flag;  // 1 when push-button click (HL edge) occurred
    uint8_t clamp_enable;      // 1 = clamp value within [min_val, max_val]
    int32_t min_val;
    int32_t max_val;
} rotary_encoder_par;

/*** V-Table (Shared in Flash) ***/
typedef const struct {
    void (*update)(rotary_encoder_par* par);                      // Sample CLK, DT & SW via EXPLODE
    int32_t (*read)(rotary_encoder_par* par);                     // Atomic read of current value
    void (*set_value)(rotary_encoder_par* par, int32_t val);      // Preset value
    void (*set_limits)(rotary_encoder_par* par, uint8_t enable, int32_t min_val, int32_t max_val);
    uint8_t (*button_pressed)(rotary_encoder_par* par);           // Returns 1 once per click & clears flag
    uint8_t (*button_held)(rotary_encoder_par* par);              // Returns 1 while SW is held LOW
} rotary_encoder_run;

/*** Multi-Instance Handle ***/
typedef struct {
    rotary_encoder_par par;
    rotary_encoder_run* run;
} ROTARY_ENCODER_Handle;

ROTARY_ENCODER_Handle rotary_encoder_enable(
    Atmega324A_GpioRegister* gpio,
    uint8_t clk_bit,
    uint8_t dt_bit,
    uint8_t sw_bit
);

#endif
/*** EOF ***/

