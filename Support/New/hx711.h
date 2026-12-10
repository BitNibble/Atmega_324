/**********************************************************************
    HX711 (Non-Blocking & Blocking 24-Bit Load Cell ADC)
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
#define HX711_ADC_BITS  24U
#define HX711_VECT_SIZE 4U

// Gain / Channel Selection
#define HX711_GAIN_128  128U // Channel A, Gain 128 (1 extra pulse)
#define HX711_GAIN_32   32U  // Channel B, Gain 32  (2 extra pulses)
#define HX711_GAIN_64   64U  // Channel A, Gain 64  (3 extra pulses)

/*** Calibration Table (Per-Gain Zero Offset & Scale Divisor) ***/
typedef struct {
    int32_t offset_32;
    int32_t offset_64;
    int32_t offset_128;
    float divfactor_32;
    float divfactor_64;
    float divfactor_128;
    uint8_t status;
} HX711_Calibration;

/*** Parameters (Per-Instance State) ***/
typedef struct {
    Atmega324A_GpioRegister* dout_gpio;
    uint8_t dout_mask;
    Atmega324A_GpioRegister* sck_gpio;
    uint8_t sck_mask;

    volatile uint8_t readflag;     // 1 while 24-bit shift sequence is active
    volatile uint8_t trigger;      // 1 when a new 24-bit sample is ready
    uint8_t amplify;               // 1 (128), 2 (32), or 3 (64) trailing pulses
    uint8_t ampcount;              // Countdown for trailing gain pulses
    uint8_t bitcount;              // Countdown for 24 data bits
    uint8_t buffer[HX711_VECT_SIZE];
    uint8_t bufferindex;

    int32_t raw_reading;           // Latest sign-extended 24-bit raw reading
    int64_t sum;                   // Accumulator for non-blocking average
    uint8_t av_n;                  // Sample counter for non-blocking average
    float raw_mean;                // Latest averaged raw reading
    HX711_Calibration cal_data;
} hx711_par;

/*** V-Table (Shared in Flash) ***/
typedef const struct {
    uint8_t (*get_amplify)(hx711_par* par);
    void (*set_amplify)(hx711_par* par, uint8_t gain);
    uint8_t (*query)(hx711_par* par);                     // Arm conversion when DOUT drops LOW
    int32_t (*read_raw)(hx711_par* par);                  // Step 1 bit per call (Timer ISR or fast loop)
    int32_t (*read_blocking)(hx711_par* par);             // Complete 24-bit read in one call
    float (*raw_average)(hx711_par* par, uint8_t n);      // Non-blocking N-sample running mean
    float (*get_units)(hx711_par* par);                   // Calibrated weight using active gain's offset/div
    void (*tare)(hx711_par* par, uint8_t samples);        // Zero active gain offset
    uint8_t (*get_readflag)(hx711_par* par);
    HX711_Calibration* (*get_cal)(hx711_par* par);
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
    uint8_t sck_bit
);

#endif
/*** EOF ***/

