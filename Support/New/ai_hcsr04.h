/**********************************************************************
    HC-SR04 (Ultrasonic Distance Sensor, 2cm..400cm)
Author:   <sergio.salazar.santos@gmail.com>
License:  GNU General Public License
Hardware: Atmega324A
Date:     10/12/2026
**********************************************************************/
#ifndef _HCSR04_H_
	#define _HCSR04_H_

/*** Library ***/
#include "atmega324a.h"

/*** Constant & Macro ***/
#define HCSR04_OUT_OF_RANGE 0xFFFFU
#define HCSR04_MAX_ECHO_US  25000UL // ~430 cm max valid echo pulse width

/*** Parameters (Per-Instance State) ***/
typedef struct {
    Atmega324A_GpioRegister* trig_gpio;
    uint8_t trig_mask;
    Atmega324A_GpioRegister* echo_gpio;
    uint8_t echo_mask;

    float us_per_cm;         // Round-trip us per cm (default 58.31f @ 20 °C)
    uint16_t pulse_us;       // Measured high echo pulse width in microseconds
    uint16_t distance_mm;    // Distance in millimeters (HCSR04_OUT_OF_RANGE if invalid)
    float distance_cm;       // Distance in centimeters (-1.0f if out of range)
    uint8_t valid;           // 1 if echo was received within valid range
} hcsr04_par;

/*** V-Table (Shared in Flash) ***/
typedef const struct {
    float (*read_cm)(hcsr04_par* par);                         // Trigger ping & return cm (-1.0f if out of range)
    uint16_t (*read_mm)(hcsr04_par* par);                      // Trigger ping & return mm (0xFFFF if out of range)
    float (*read_average_cm)(hcsr04_par* par, uint8_t samples);// Trigger N pings & return filtered average cm
    void (*set_temperature)(hcsr04_par* par, float temp_c);    // Compensate speed of sound for ambient °C
} hcsr04_run;

/*** Multi-Instance Handle ***/
typedef struct {
    hcsr04_par par;
    hcsr04_run* run;
} HCSR04_Handle;

HCSR04_Handle hcsr04_enable(
    Atmega324A_GpioRegister* trig_gpio,
    uint8_t trig_bit,
    Atmega324A_GpioRegister* echo_gpio,
    uint8_t echo_bit
);

#endif
/*** EOF ***/

