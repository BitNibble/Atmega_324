/**********************************************************************
    WS2812 (Cycle-Accurate 800 kHz Addressable RGB LED Driver @ 16 MHz)
Author:   <sergio.salazar.santos@gmail.com>
License:  GNU General Public License
Hardware: Atmega324A @ 16 MHz
Date:     10/12/2026
**********************************************************************/
/*** Library ***/
#include "ws2812.h"

/*** Procedure & Function Declaration ***/
static void WS2812_set_pixel(ws2812_par* par, uint16_t idx, uint8_t r, uint8_t g, uint8_t b);
static void WS2812_fill(ws2812_par* par, uint8_t r, uint8_t g, uint8_t b);
static void WS2812_clear(ws2812_par* par);
static void WS2812_set_brightness(ws2812_par* par, uint8_t brightness);
static void WS2812_show(ws2812_par* par);

/*** Shared V-Table ***/
static ws2812_run run_setup = {
    .set_pixel      = WS2812_set_pixel,
    .fill           = WS2812_fill,
    .clear          = WS2812_clear,
    .set_brightness = WS2812_set_brightness,
    .show           = WS2812_show
};

/*** Cycle-Accurate 800 kHz Byte Transmitter (@ 16 MHz = 20 cycles/bit) ***/
static void WS2812_send_byte(volatile uint8_t* port_reg, uint8_t hi_val, uint8_t lo_val, uint8_t byte)
{
    uint8_t bit_cnt = 8U;

    asm volatile(
        "1:                         \n\t"
        "st   %a[port], %[hi]       \n\t" // [2] Drive DIN HIGH (T=0 ns)
        "sbrs %[data], 7            \n\t" // [1/2] Skip next if bit 7 == 1
        "st   %a[port], %[lo]       \n\t" // [2] Bit==0: Drive DIN LOW at cycle 5 (~312 ns)
        "lsl  %[data]               \n\t" // [1] Shift next bit into MSB
        "nop                        \n\t" // [1]
        "nop                        \n\t" // [1]
        "nop                        \n\t" // [1]
        "nop                        \n\t" // [1]
        "nop                        \n\t" // [1]
        "st   %a[port], %[lo]       \n\t" // [2] Bit==1: Drive DIN LOW at cycle 12 (~750 ns)
        "nop                        \n\t" // [1]
        "nop                        \n\t" // [1]
        "nop                        \n\t" // [1]
        "nop                        \n\t" // [1]
        "dec  %[cnt]                \n\t" // [1]
        "brne 1b                    \n\t" // [2] Loop back (Total = 20 cycles = 1.25 us)
        : [data] "+r" (byte),
          [cnt]  "+r" (bit_cnt)
        : [port] "e"  (port_reg),
          [hi]   "r"  (hi_val),
          [lo]   "r"  (lo_val)
    );
}

/*** Constructor ***/
WS2812_Handle ws2812_enable(
    Atmega324A_GpioRegister* gpio,
    uint8_t pin_bit,
    WS2812_RGB* buffer,
    uint16_t num_leds
)
{
    uint8_t mask = (uint8_t)(1U << (pin_bit & 0x07));

    gpio->ddr.var  |=  mask;
    gpio->port.var &= ~mask;

    WS2812_Handle setup = {
        .par = {
            .gpio       = gpio,
            .pin_mask   = mask,
            .brightness = 255U,
            .num_leds   = num_leds,
            .leds       = buffer
        },
        .run = &run_setup
    };

    WS2812_clear(&setup.par);
    WS2812_show(&setup.par);
    return setup;
}

/*** Procedure & Function Definition ***/
static void WS2812_set_pixel(ws2812_par* par, uint16_t idx, uint8_t r, uint8_t g, uint8_t b)
{
    if(par->leds && idx < par->num_leds){
        par->leds[idx].r = r;
        par->leds[idx].g = g;
        par->leds[idx].b = b;
    }
}

static void WS2812_fill(ws2812_par* par, uint8_t r, uint8_t g, uint8_t b)
{
    if(!par->leds) return;
    for(uint16_t i = 0; i < par->num_leds; i++){
        par->leds[i].r = r;
        par->leds[i].g = g;
        par->leds[i].b = b;
    }
}

static void WS2812_clear(ws2812_par* par)
{
    WS2812_fill(par, 0U, 0U, 0U);
}

static void WS2812_set_brightness(ws2812_par* par, uint8_t brightness)
{
    par->brightness = brightness;
}

static void WS2812_show(ws2812_par* par)
{
    if(!par->leds || par->num_leds == 0U) return;

    uint16_t scale = (uint16_t)par->brightness + 1U;

    ATOMIC_BLOCK(ATOMIC_RESTORESTATE)
    {
        uint8_t base = par->gpio->port.var;
        uint8_t hi   = (uint8_t)(base | par->pin_mask);
        uint8_t lo   = (uint8_t)(base & ~par->pin_mask);

        for(uint16_t i = 0; i < par->num_leds; i++){
            uint8_t g = (uint8_t)(((uint16_t)par->leds[i].g * scale) >> 8);
            uint8_t r = (uint8_t)(((uint16_t)par->leds[i].r * scale) >> 8);
            uint8_t b = (uint8_t)(((uint16_t)par->leds[i].b * scale) >> 8);

            // WS2812 expects GRB byte order
            WS2812_send_byte(&par->gpio->port.var, hi, lo, g);
            WS2812_send_byte(&par->gpio->port.var, hi, lo, r);
            WS2812_send_byte(&par->gpio->port.var, hi, lo, b);
        }
    }

    _delay_us(60); // > 50 us reset pulse latches colors onto LEDs
}

/*** EOF ***/

