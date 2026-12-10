/**********************************************************************
    HX711 (Non-Blocking & Blocking 24-Bit Load Cell ADC)
Author:   <sergio.salazar.santos@gmail.com>
License:  GNU General Public License
Hardware: Atmega324A
Date:     10/12/2026
**********************************************************************/
/*** Library ***/
#include "hx711.h"

/*** Default 50 Kg Load Cell Calibration ***/
static const HX711_Calibration HX711_Default_50Kg = {
    .offset_32     = 35800L,
    .offset_64     = 71600L,
    .offset_128    = 143200L,
    .divfactor_32  = 23.0f,
    .divfactor_64  = 46.0f,
    .divfactor_128 = 92.0f,
    .status        = 0
};

/*** Procedure & Function Declaration ***/
static uint8_t HX711_get_amplify(hx711_par* par);
static void HX711_set_amplify(hx711_par* par, uint8_t gain);
static uint8_t HX711_query(hx711_par* par);
static int32_t HX711_read_raw(hx711_par* par);
static int32_t HX711_read_blocking(hx711_par* par);
static float HX711_raw_average(hx711_par* par, uint8_t n);
static float HX711_get_units(hx711_par* par);
static void HX711_tare(hx711_par* par, uint8_t samples);
static uint8_t HX711_get_readflag(hx711_par* par);
static HX711_Calibration* HX711_get_cal(hx711_par* par);
static void HX711_power_down(hx711_par* par);
static void HX711_power_up(hx711_par* par);

/*** Shared V-Table ***/
static hx711_run run_setup = {
    .get_amplify   = HX711_get_amplify,
    .set_amplify   = HX711_set_amplify,
    .query         = HX711_query,
    .read_raw      = HX711_read_raw,
    .read_blocking = HX711_read_blocking,
    .raw_average   = HX711_raw_average,
    .get_units     = HX711_get_units,
    .tare          = HX711_tare,
    .get_readflag  = HX711_get_readflag,
    .get_cal       = HX711_get_cal,
    .power_down    = HX711_power_down,
    .power_up      = HX711_power_up
};

/*** Constructor ***/
HX711_Handle hx711_enable(
    Atmega324A_GpioRegister* dout_gpio,
    uint8_t dout_bit,
    Atmega324A_GpioRegister* sck_gpio,
    uint8_t sck_bit
)
{
    uint8_t d_mask = (uint8_t)(1U << (dout_bit & 0x07));
    uint8_t s_mask = (uint8_t)(1U << (sck_bit  & 0x07));

    // DOUT as input with pull-up; PD_SCK as output driven LOW
    dout_gpio->ddr.var  &= ~d_mask;
    dout_gpio->port.var |=  d_mask;

    sck_gpio->ddr.var   |=  s_mask;
    sck_gpio->port.var  &= ~s_mask;

    HX711_Handle setup = {
        .par = {
            .dout_gpio   = dout_gpio,
            .dout_mask   = d_mask,
            .sck_gpio    = sck_gpio,
            .sck_mask    = s_mask,
            .readflag    = 0,
            .trigger     = 0,
            .amplify     = 1,
            .ampcount    = 1,
            .bitcount    = HX711_ADC_BITS,
            .buffer      = {0, 0, 0, 0},
            .bufferindex = HX711_VECT_SIZE - 1U,
            .raw_reading = 0L,
            .sum         = 0LL,
            .av_n        = 0,
            .raw_mean    = 0.0f,
            .cal_data    = HX711_Default_50Kg
        },
        .run = &run_setup
    };

    return setup;
}

/*** Internal Bit Pulse Helper ***/
static uint8_t HX711_read_bit(hx711_par* par)
{
    uint8_t bit_val;
    ATOMIC_BLOCK(ATOMIC_RESTORESTATE)
    {
        par->sck_gpio->port.var |= par->sck_mask;
        _delay_us(1);
        bit_val = (par->dout_gpio->pin.var & par->dout_mask) ? 1U : 0U;
        par->sck_gpio->port.var &= ~par->sck_mask;
    }
    return bit_val;
}

/*** Procedure & Function Definition ***/
static uint8_t HX711_get_amplify(hx711_par* par)
{
    return par->amplify;
}

static void HX711_set_amplify(hx711_par* par, uint8_t gain)
{
    switch(gain){
        case 32:
            par->amplify  = 2U; // Channel B, Gain 32
            par->ampcount = 2U;
            break;
        case 64:
            par->amplify  = 3U; // Channel A, Gain 64
            par->ampcount = 3U;
            break;
        case 128:
        default:
            par->amplify  = 1U; // Channel A, Gain 128
            par->ampcount = 1U;
            break;
    }
}

static uint8_t HX711_query(hx711_par* par)
{
    uint8_t flag = 0;
    if(!par->readflag){
        if(!(par->dout_gpio->pin.var & par->dout_mask)){
            par->readflag = 1;
            flag = 1;
        }
    }
    return flag;
}

static int32_t HX711_read_raw(hx711_par* par)
{
    uint8_t aindex = par->bufferindex - 1U;
    uint8_t bindex = par->bitcount - 1U;

    if(par->readflag){
        if(par->bitcount){
            if(HX711_read_bit(par)){
                par->buffer[aindex] |= (uint8_t)(1U << (bindex - (aindex * 8U)));
            }
            par->bitcount--;
            if(par->bitcount == 16U) par->bufferindex = 2U;
            if(par->bitcount == 8U)  par->bufferindex = 1U;
        } else {
            if(par->ampcount){
                (void)HX711_read_bit(par);
                par->ampcount--;
            } else {
                // Sign-extend 24-bit two's complement MSB into byte 3
                par->buffer[3] = (par->buffer[2] & 0x80U) ? 0xFFU : 0x00U;

                par->raw_reading = *((int32_t*)par->buffer);
                par->bitcount    = HX711_ADC_BITS;
                par->bufferindex = HX711_VECT_SIZE - 1U;
                par->ampcount    = par->amplify;
                par->buffer[0]   = 0;
                par->buffer[1]   = 0;
                par->buffer[2]   = 0;
                par->buffer[3]   = 0;
                par->trigger     = 1;
                par->readflag    = 0;
            }
        }
    }
    return par->raw_reading;
}

static int32_t HX711_read_blocking(hx711_par* par)
{
    uint16_t timeout = 2000U;
    while(!HX711_query(par) && !par->readflag){
        if(--timeout == 0U) return par->raw_reading;
        _delay_us(100);
    }
    while(par->readflag){
        (void)HX711_read_raw(par);
        _delay_us(1);
    }
    par->trigger = 0;
    return par->raw_reading;
}

static float HX711_raw_average(hx711_par* par, uint8_t n)
{
    if(n == 0U) n = 1U;
    if(par->trigger){
        if(par->av_n < n){
            par->sum += par->raw_reading;
            par->av_n++;
        } else {
            par->raw_mean = (float)par->sum / (float)n;
            par->sum      = par->raw_reading;
            par->av_n     = 1U;
        }
        par->trigger = 0;
    }
    return par->raw_mean;
}

static float HX711_get_units(hx711_par* par)
{
    int32_t offset = par->cal_data.offset_128;
    float div      = par->cal_data.divfactor_128;

    if(par->amplify == 2U){
        offset = par->cal_data.offset_32;
        div    = par->cal_data.divfactor_32;
    } else if(par->amplify == 3U){
        offset = par->cal_data.offset_64;
        div    = par->cal_data.divfactor_64;
    }

    return (div != 0.0f) ? ((par->raw_mean - (float)offset) / div) : 0.0f;
}

static void HX711_tare(hx711_par* par, uint8_t samples)
{
    if(samples == 0U) samples = 10U;
    int64_t acc = 0;
    for(uint8_t i = 0; i < samples; i++){
        acc += HX711_read_blocking(par);
    }
    int32_t zero = (int32_t)(acc / samples);

    if(par->amplify == 2U)      par->cal_data.offset_32  = zero;
    else if(par->amplify == 3U) par->cal_data.offset_64  = zero;
    else                        par->cal_data.offset_128 = zero;

    par->raw_mean = (float)zero;
}

static uint8_t HX711_get_readflag(hx711_par* par)
{
    return par->readflag;
}

static HX711_Calibration* HX711_get_cal(hx711_par* par)
{
    return &par->cal_data;
}

static void HX711_power_down(hx711_par* par)
{
    par->sck_gpio->port.var &= ~par->sck_mask;
    par->sck_gpio->port.var |=  par->sck_mask;
    _delay_us(70);
}

static void HX711_power_up(hx711_par* par)
{
    par->sck_gpio->port.var &= ~par->sck_mask;
}

/*** EOF ***/

