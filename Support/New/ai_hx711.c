/**********************************************************************
    HX711 (24-Bit Load Cell / Piezoelectric Weight Scale ADC)
Author:   <sergio.salazar.santos@gmail.com>
License:  GNU General Public License
Hardware: Atmega324A
Date:     10/12/2026
**********************************************************************/
/*** Library ***/
#include "hx711.h"

/*** Procedure & Function Declaration ***/
static uint8_t HX711_is_ready(hx711_par* par);
static void HX711_set_gain(hx711_par* par, uint8_t gain);
static int32_t HX711_read_raw(hx711_par* par);
static int32_t HX711_read_average(hx711_par* par, uint8_t samples);
static void HX711_tare(hx711_par* par, uint8_t samples);
static void HX711_set_scale(hx711_par* par, float counts_per_unit);
static float HX711_calibrate(hx711_par* par, float known_weight, uint8_t samples);
static int32_t HX711_get_net_raw(hx711_par* par, uint8_t samples);
static float HX711_get_units(hx711_par* par, uint8_t samples);
static void HX711_power_down(hx711_par* par);
static void HX711_power_up(hx711_par* par);

/*** Shared V-Table ***/
static hx711_run run_setup = {
    .is_ready     = HX711_is_ready,
    .set_gain     = HX711_set_gain,
    .read_raw     = HX711_read_raw,
    .read_average = HX711_read_average,
    .tare         = HX711_tare,
    .set_scale    = HX711_set_scale,
    .calibrate    = HX711_calibrate,
    .get_net_raw  = HX711_get_net_raw,
    .get_units    = HX711_get_units,
    .power_down   = HX711_power_down,
    .power_up     = HX711_power_up
};

/*** Constructor ***/
HX711_Handle hx711_enable(
    Atmega324A_GpioRegister* dout_gpio,
    uint8_t dout_bit,
    Atmega324A_GpioRegister* sck_gpio,
    uint8_t sck_bit,
    uint8_t gain
)
{
    uint8_t d_mask = (uint8_t)(1U << (dout_bit & 0x07));
    uint8_t s_mask = (uint8_t)(1U << (sck_bit  & 0x07));

    // DOUT as input with pull-up enabled; PD_SCK as output driven LOW (active mode)
    dout_gpio->ddr.var  &= ~d_mask;
    dout_gpio->port.var |=  d_mask;

    sck_gpio->ddr.var   |=  s_mask;
    sck_gpio->port.var  &= ~s_mask;

    uint8_t valid_gain = (gain >= 1U && gain <= 3U) ? gain : HX711_CH_A_GAIN_128;

    HX711_Handle setup = {
        .par = {
            .dout_gpio   = dout_gpio,
            .dout_mask   = d_mask,
            .sck_gpio    = sck_gpio,
            .sck_mask    = s_mask,
            .gain_pulses = valid_gain,
            .offset      = 0L,
            .scale       = 1.0f,
            .last_raw    = 0L,
            .last_units  = 0.0f
        },
        .run = &run_setup
    };

    return setup;
}

/*** Procedure & Function Definition ***/
static uint8_t HX711_is_ready(hx711_par* par)
{
    // HX711 pulls DOUT LOW when 24-bit conversion data is ready
    return (par->dout_gpio->pin.var & par->dout_mask) ? 0U : 1U;
}

static uint8_t HX711_pulse_bit(hx711_par* par)
{
    uint8_t bit_val;

    // Atomic per-bit pulse prevents any ISR from holding PD_SCK HIGH > 60 us (power-down trigger)
    ATOMIC_BLOCK(ATOMIC_RESTORESTATE)
    {
        par->sck_gpio->port.var |= par->sck_mask;
        _delay_us(1);
        bit_val = (par->dout_gpio->pin.var & par->dout_mask) ? 1U : 0U;
        par->sck_gpio->port.var &= ~par->sck_mask;
        _delay_us(1);
    }

    return bit_val;
}

static void HX711_set_gain(hx711_par* par, uint8_t gain)
{
    if(gain >= 1U && gain <= 3U){
        par->gain_pulses = gain;
        (void)HX711_read_raw(par); // Dummy read applies new channel/gain immediately
    }
}

static int32_t HX711_read_raw(hx711_par* par)
{
    uint16_t timeout = 2000U;
    while(!HX711_is_ready(par)){
        if(--timeout == 0U){
            return par->last_raw;
        }
        _delay_us(100);
    }

    uint32_t raw = 0UL;

    // Clock out 24 bits MSB first
    for(uint8_t i = 0; i < 24U; i++){
        raw = (raw << 1) | HX711_pulse_bit(par);
    }

    // Send 1, 2, or 3 extra pulses to select channel & gain for next conversion
    for(uint8_t g = 0; g < par->gain_pulses; g++){
        (void)HX711_pulse_bit(par);
    }

    // Sign-extend 24-bit two's complement value to signed 32-bit integer
    if(raw & 0x00800000UL){
        raw |= 0xFF000000UL;
    }

    par->last_raw = (int32_t)raw;
    return par->last_raw;
}

static int32_t HX711_read_average(hx711_par* par, uint8_t samples)
{
    if(samples == 0U) samples = 1U;

    int64_t sum = 0;
    for(uint8_t i = 0; i < samples; i++){
        sum += HX711_read_raw(par);
    }
    return (int32_t)(sum / samples);
}

static void HX711_tare(hx711_par* par, uint8_t samples)
{
    par->offset = HX711_read_average(par, (samples > 0U) ? samples : 10U);
}

static void HX711_set_scale(hx711_par* par, float counts_per_unit)
{
    if(counts_per_unit != 0.0f){
        par->scale = counts_per_unit;
    }
}

static float HX711_calibrate(hx711_par* par, float known_weight, uint8_t samples)
{
    if(known_weight == 0.0f) return par->scale;

    int32_t net = HX711_read_average(par, (samples > 0U) ? samples : 10U) - par->offset;
    par->scale = (float)net / known_weight;
    return par->scale;
}

static int32_t HX711_get_net_raw(hx711_par* par, uint8_t samples)
{
    return HX711_read_average(par, samples) - par->offset;
}

static float HX711_get_units(hx711_par* par, uint8_t samples)
{
    int32_t net = HX711_get_net_raw(par, samples);
    par->last_units = (float)net / par->scale;
    return par->last_units;
}

static void HX711_power_down(hx711_par* par)
{
    par->sck_gpio->port.var &= ~par->sck_mask;
    par->sck_gpio->port.var |=  par->sck_mask;
    _delay_us(70); // > 60 us enters <1 uA power-down mode
}

static void HX711_power_up(hx711_par* par)
{
    par->sck_gpio->port.var &= ~par->sck_mask;
}

/*** EOF ***/

