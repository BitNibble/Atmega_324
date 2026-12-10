/**********************************************************************
    WS2812 (Cycle-Accurate 800 kHz Addressable RGB LED Driver @ 16 MHz)
Author:   <sergio.salazar.santos@gmail.com>
License:  GNU General Public License
Hardware: Atmega324A @ 16 MHz
Date:     10/12/2026
**********************************************************************/
#ifndef _WS2812_H_
	#define _WS2812_H_

/*** Library ***/
#include "atmega324a.h"

/*** Constant & Macro ***/
#if F_CPU != 16000000UL
	#warning "WS2812 assembly timing is tuned for F_CPU = 16 MHz"
#endif

typedef struct {
    uint8_t r;
    uint8_t g;
    uint8_t b;
} WS2812_RGB;

/*** Parameter (Per-Instance State) ***/
typedef struct {
    Atmega324A_GpioRegister* gpio;
    uint8_t pin_mask;
    uint8_t brightness;      // 0..255 master brightness scaler (255 = 100%)
    uint16_t num_leds;       // Number of LEDs in user-supplied buffer
    WS2812_RGB* leds;        // User-allocated LED array (zero malloc!)
} ws2812_par;

/*** V-Table (Shared in Flash) ***/
typedef const struct {
    void (*set_pixel)(ws2812_par* par, uint16_t idx, uint8_t r, uint8_t g, uint8_t b);
    void (*fill)(ws2812_par* par, uint8_t r, uint8_t g, uint8_t b);
    void (*clear)(ws2812_par* par);
    void (*set_brightness)(ws2812_par* par, uint8_t brightness);
    void (*show)(ws2812_par* par);
} ws2812_run;

/*** Multi-Instance Handle ***/
typedef struct {
    ws2812_par par;
    ws2812_run* run;
} WS2812_Handle;

WS2812_Handle ws2812_enable(
    Atmega324A_GpioRegister* gpio,
    uint8_t pin_bit,
    WS2812_RGB* buffer,
    uint16_t num_leds
);

#endif
/*** EOF ***/

