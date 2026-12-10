/**********************************************************************
    HX711 (24-Bit Load Cell / Piezoelectric Weight Scale ADC)
Author:   <sergio.salazar.santos@gmail.com>
License:  GNU General Public License
Hardware: Atmega324A
Date:     10/12/2026
**********************************************************************/
#ifndef _HX711_H_
	#define _HX711_H_

/*** Library ***/
#include "atmega324a.h"

/*** Constant & Macro ***/
// Gain / Channel Selection (Number of extra PD_SCK pulses: 1, 2, or 3)
#define HX711_CH_A_GAIN_128 1 // 25 total pulses (Default)
#define HX711_CH_B_GAIN_32  2 // 26 total pulses
#define HX711_CH_A_GAIN_64  3 // 27 total pulses

/*** Parameters (Per-Instance State) ***/
typedef struct {
    Atmega324A_GpioRegister* dout_gpio;
    uint8_t dout_mask;

    Atmega324A_GpioRegister* sck_gpio;
    uint8_t sck_mask;

    uint8_t gain_pulses;     // 1 (A:128), 2 (B:32), or 3 (A:64)
    int32_t offset;          // Tare zero offset (raw 24-bit signed counts)
    float scale;             // Counts per engineering unit (e.g., counts per gram)
    int32_t last_raw;        // Most recent signed 24-bit reading
    float last_units;        // Most recent calibrated weight
} hx711_par;

/*** V-Table (Shared in Flash) ***/
typedef const struct {
    uint8_t (*is_ready)(hx711_par* par);
    void (*set_gain)(hx711_par* par, uint8_t gain);
    int32_t (*read_raw)(hx711_par* par);
    int32_t (*read_average)(hx711_par* par, uint8_t samples);
    void (*tare)(hx711_par* par, uint8_t samples);
    void (*set_scale)(hx711_par* par, float counts_per_unit);
    float (*calibrate)(hx711_par* par, float known_weight, uint8_t samples);
    int32_t (*get_net_raw)(hx711_par* par, uint8_t samples);
    float (*get_units)(hx711_par* par, uint8_t samples);
    void (*power_down)(hx711_par* par);
    void (*power_up)(hx711_par* par);
} hx711_run;

/*** Multi-Instance Handle ***/
typedef struct {
    hx711_par par;
    hx711_run* run;
} HX711_Handle;

HX711_Handle hx711_enable(
    Atmega324A_GpioRegister* dout_gpio,
    uint8_t dout_bit,
    Atmega324A_GpioRegister* sck_gpio,
    uint8_t sck_bit,
    uint8_t gain
);

#endif
/*** EOF ***/

