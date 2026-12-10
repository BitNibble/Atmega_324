/**********************************************************************
    ST7789V (240x240 / 240x320 IPS SPI Color TFT Graphics Driver)
Author:   <sergio.salazar.santos@gmail.com>
License:  GNU General Public License
Hardware: Atmega324A (SPI Mode 0 or Mode 3)
Date:     10/12/2026
**********************************************************************/
#ifndef _ST7789V_H_
	#define _ST7789V_H_

/*** Library ***/
#include "atmega324a.h"
#include "atmega324a_spi.h"
#include <avr/pgmspace.h>

/*** Constant & Macro ***/
#define ST7789_CS_UNUSED       0xFF // For 6-pin GMT130 modules without a CS pin (auto-uses SPI Mode 3)
#define ST7789_RST_UNUSED      0xFF
#define ST7789_BL_UNUSED       0xFF

// ST7789V Command Set
#define ST7789_CMD_SWRESET     0x01
#define ST7789_CMD_SLPIN       0x10
#define ST7789_CMD_SLPOUT      0x11
#define ST7789_CMD_NORON       0x13
#define ST7789_CMD_INVOFF      0x20
#define ST7789_CMD_INVON       0x21 // Required for IPS panels to show true colors
#define ST7789_CMD_DISPOFF     0x28
#define ST7789_CMD_DISPON      0x29
#define ST7789_CMD_CASET       0x2A
#define ST7789_CMD_RASET       0x2B
#define ST7789_CMD_RAMWR       0x2C
#define ST7789_CMD_MADCTL      0x36
#define ST7789_CMD_COLMOD      0x3A // 0x55 = 16-bit RGB565

// Standard RGB565 Palette
#define ST7789_BLACK           0x0000U
#define ST7789_WHITE           0xFFFFU
#define ST7789_RED             0xF800U
#define ST7789_GREEN           0x07E0U
#define ST7789_BLUE            0x001FU
#define ST7789_CYAN            0x07FFU
#define ST7789_MAGENTA         0xF81FU
#define ST7789_YELLOW          0xFFE0U
#define ST7789_ORANGE          0xFD20U
#define ST7789_GRAY            0x8410U
#define ST7789_DARKGRAY        0x4208U

// Screen Orientations
#define ST7789_ROT_0           0U
#define ST7789_ROT_90          1U
#define ST7789_ROT_180         2U
#define ST7789_ROT_270         3U

#define ST7789_RGB565(r, g, b) ((uint16_t)((((r) & 0xF8U) << 8) | (((g) & 0xFCU) << 3) | ((b) >> 3)))

/*** Parameters (Per-Instance State) ***/
typedef struct {
    SPI_Handler* spi;
    Atmega324A_GpioRegister* ctrl_gpio;
    uint8_t cs_mask;       // 0 if CS-less module (uses SPI Mode 3)
    uint8_t dc_mask;
    uint8_t rst_mask;
    uint8_t bl_mask;

    uint16_t native_w;     // 240 (for 240x240 or 240x320)
    uint16_t native_h;     // 240 or 320
    uint8_t rotation;
    uint16_t width;
    uint16_t height;
    uint16_t x_offset;     // Active GRAM X offset for current rotation
    uint16_t y_offset;     // Active GRAM Y offset for current rotation
} st7789v_par;

/*** V-Table (Shared in Flash) ***/
typedef const struct {
    void (*set_rotation)(st7789v_par* par, uint8_t rotation);
    void (*backlight)(st7789v_par* par, uint8_t on);
    void (*invert_colors)(st7789v_par* par, uint8_t invert);
    void (*set_window)(st7789v_par* par, uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1);
    void (*fill_screen)(st7789v_par* par, uint16_t rgb565);
    void (*draw_pixel)(st7789v_par* par, uint16_t x, uint16_t y, uint16_t rgb565);
    void (*draw_hline)(st7789v_par* par, uint16_t x, uint16_t y, uint16_t w, uint16_t rgb565);
    void (*draw_vline)(st7789v_par* par, uint16_t x, uint16_t y, uint16_t h, uint16_t rgb565);
    void (*fill_rect)(st7789v_par* par, uint16_t x, uint16_t y, uint16_t w, uint16_t h, uint16_t rgb565);
    void (*draw_rect)(st7789v_par* par, uint16_t x, uint16_t y, uint16_t w, uint16_t h, uint16_t rgb565);
    void (*draw_line)(st7789v_par* par, int16_t x0, int16_t y0, int16_t x1, int16_t y1, uint16_t rgb565);
    void (*draw_circle)(st7789v_par* par, int16_t xc, int16_t yc, int16_t r, uint16_t rgb565);
    void (*draw_char)(st7789v_par* par, uint16_t x, uint16_t y, char c, uint16_t fg, uint16_t bg, uint8_t scale);
    void (*draw_str)(st7789v_par* par, uint16_t x, uint16_t y, const char* s, uint16_t fg, uint16_t bg, uint8_t scale);
    void (*draw_int)(st7789v_par* par, uint16_t x, uint16_t y, int32_t num, uint16_t fg, uint16_t bg, uint8_t scale);
    void (*draw_float)(st7789v_par* par, uint16_t x, uint16_t y, float num, uint8_t decimals, uint16_t fg, uint16_t bg, uint8_t scale);
} st7789v_run;

/*** Multi-Instance Handle ***/
typedef struct {
    st7789v_par par;
    st7789v_run* run;
} ST7789V_Handle;

ST7789V_Handle st7789v_enable(
    Atmega324A_GpioRegister* ctrl_gpio,
    uint8_t cs_bit,
    uint8_t dc_bit,
    uint8_t rst_bit,
    uint8_t bl_bit,
    uint16_t native_w,
    uint16_t native_h,
    uint8_t rotation
);

#endif
/*** EOF ***/

