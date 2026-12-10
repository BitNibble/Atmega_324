/**********************************************************************
    HC-SR04 (Ultrasonic Distance Sensor, 2cm..400cm)
Author:   <sergio.salazar.santos@gmail.com>
License:  GNU General Public License
Hardware: Atmega324A
Date:     10/12/2026
**********************************************************************/
/*** Library ***/
#include "hcsr04.h"

/*** Procedure & Function Declaration ***/
static float HCSR04_read_cm(hcsr04_par* par);
static uint16_t HCSR04_read_mm(hcsr04_par* par);
static float HCSR04_read_average_cm(hcsr04_par* par, uint8_t samples);
static void HCSR04_set_temperature(hcsr04_par* par, float temp_c);

/*** Shared V-Table ***/
static hcsr04_run run_setup = {
    .read_cm         = HCSR04_read_cm,
    .read_mm         = HCSR04_read_mm,
    .read_average_cm = HCSR04_read_average_cm,
    .set_temperature = HCSR04_set_temperature
};

/*** Constructor ***/
HCSR04_Handle hcsr04_enable(
    Atmega324A_GpioRegister* trig_gpio,
    uint8_t trig_bit,
    Atmega324A_GpioRegister* echo_gpio,
    uint8_t echo_bit
)
{
    uint8_t t_mask = (uint8_t)(1U << (trig_bit & 0x07));
    uint8_t e_mask = (uint8_t)(1U << (echo_bit & 0x07));

    // TRIG as output driven LOW; ECHO as floating input
    trig_gpio->ddr.var  |=  t_mask;
    trig_gpio->port.var &= ~t_mask;

    echo_gpio->ddr.var  &= ~e_mask;
    echo_gpio->port.var &= ~e_mask;

    HCSR04_Handle setup = {
        .par = {
            .trig_gpio   = trig_gpio,
            .trig_mask   = t_mask,
            .echo_gpio   = echo_gpio,
            .echo_mask   = e_mask,
            .us_per_cm   = 58.31f, // Speed of sound @ 20 °C = 343.2 m/s -> 58.31 us/cm round-trip
            .pulse_us    = 0U,
            .distance_mm = HCSR04_OUT_OF_RANGE,
            .distance_cm = -1.0f,
            .valid       = 0U
        },
        .run = &run_setup
    };

    return setup;
}

/*** Internal Ultrasonic Ping Measurement ***/
static uint8_t HCSR04_measure(hcsr04_par* par)
{
    uint32_t us = 0UL;
    uint16_t wait_start = 5000U; // ~5 ms max wait for ultrasonic burst transmission

    // Ensure clean LOW before 10 us trigger pulse
    par->trig_gpio->port.var &= ~par->trig_mask;
    _delay_us(2);
    par->trig_gpio->port.var |= par->trig_mask;
    _delay_us(10);
    par->trig_gpio->port.var &= ~par->trig_mask;

    // Wait for ECHO pin to go HIGH
    while(!(par->echo_gpio->pin.var & par->echo_mask)){
        if(--wait_start == 0U){
            par->valid       = 0U;
            par->pulse_us    = 0U;
            par->distance_mm = HCSR04_OUT_OF_RANGE;
            par->distance_cm = -1.0f;
            return 0U;
        }
        _delay_us(1);
    }

    // Measure ECHO HIGH duration in 1 us steps
    while(par->echo_gpio->pin.var & par->echo_mask){
        if(++us > HCSR04_MAX_ECHO_US){
            par->valid       = 0U;
            par->pulse_us    = (uint16_t)us;
            par->distance_mm = HCSR04_OUT_OF_RANGE;
            par->distance_cm = -1.0f;
            return 0U;
        }
        _delay_us(1);
    }

    par->valid       = 1U;
    par->pulse_us    = (uint16_t)us;
    par->distance_cm = (float)us / par->us_per_cm;
    par->distance_mm = (uint16_t)(par->distance_cm * 10.0f);

    return 1U;
}

/*** Procedure & Function Definition ***/
static float HCSR04_read_cm(hcsr04_par* par)
{
    (void)HCSR04_measure(par);
    return par->distance_cm;
}

static uint16_t HCSR04_read_mm(hcsr04_par* par)
{
    (void)HCSR04_measure(par);
    return par->distance_mm;
}

static float HCSR04_read_average_cm(hcsr04_par* par, uint8_t samples)
{
    if(samples == 0U) samples = 3U;

    float sum = 0.0f;
    uint8_t good = 0U;

    for(uint8_t i = 0U; i < samples; i++){
        if(HCSR04_measure(par)){
            sum += par->distance_cm;
            good++;
        }
        _delay_ms(30); // Prevent ultrasonic echo crosstalk between pings
    }

    if(good == 0U){
        par->valid       = 0U;
        par->distance_cm = -1.0f;
        par->distance_mm = HCSR04_OUT_OF_RANGE;
        return -1.0f;
    }

    par->valid       = 1U;
    par->distance_cm = sum / (float)good;
    par->distance_mm = (uint16_t)(par->distance_cm * 10.0f);
    return par->distance_cm;
}

static void HCSR04_set_temperature(hcsr04_par* par, float temp_c)
{
    // Speed of sound c = 331.3 + 0.606 * T (m/s); round-trip us/cm = 20000 / c
    float speed_ms = 331.3f + (0.606f * temp_c);
    if(speed_ms > 250.0f && speed_ms < 450.0f){
        par->us_per_cm = 20000.0f / speed_ms;
    }
}

/*** EOF ***/

