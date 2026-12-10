/**********************************************************************
    ILI9488 (320x480 SPI Color TFT Graphics Display Driver)
Author:   <sergio.salazar.santos@gmail.com>
License:  GNU General Public License
Hardware: Atmega324A (SPI Mode 0)
Date:     10/12/2026
**********************************************************************/
#ifndef _ILI9488_H_
	#define _ILI9488_H_

/*** Library ***/
#include "atmega324a.h"
#include "atmega324a_spi.h"
#include <avr/pgmspace.h>

/*** Constant & Macro ***/
#define ILI9488_NATIVE_WIDTH   320U
#define ILI9488_NATIVE_HEIGHT  480U
#define ILI9488_RST_UNUSED     0xFF
#define ILI9488_BL_UNUSED      0xFF

// ILI9488 Command Set
#define ILI9488_CMD_SWRESET    0x01
#define ILI9488_CMD_SLPOUT     0x11
#define ILI9488_CMD_DISPOFF    0x28
#define ILI9488_CMD_DISPON     0x29
#define ILI9488_CMD_CASET      0x2A // Column Address Set
#define ILI9488_CMD_PASET      0x2B // Page (Row) Address Set
#define ILI9488_CMD_RAMWR      0x2C // Memory Write
#define ILI9488_CMD_MADCTL     0x36 // Memory Access Control (Rotation / BGR)
#define ILI9488_CMD_COLMOD     0x3A // Interface Pixel Format (0x66 = 18-bit RGB666 for SPI)
#define ILI9488_CMD_IFMODE     0xB0 // Interface Mode Control
#define ILI9488_CMD_FRMCTR1    0xB1 // Frame Rate Control
#define ILI9488_CMD_INVCTR     0xB4 // Display Inversion Control
#define ILI9488_CMD_DFUNCTR    0xB6 // Display Function Control
#define ILI9488_CMD_PWCTR1     0xC0 // Power Control 1
#define ILI9488_CMD_PWCTR2     0xC1 // Power Control 2
#define ILI9488_CMD_VMCTR1     0xC5 // VCOM Control 1
#define ILI9488_CMD_PGAMCTRL   0xE0 // Positive Gamma Control
#define ILI9488_CMD_NGAMCTRL   0xE1 // Negative Gamma Control

// Standard RGB565 Palette
#define ILI9488_BLACK          0x0000U
#define ILI9488_WHITE          0xFFFFU
#define ILI9488_RED            0xF800U
#define ILI9488_GREEN          0x07E0U
#define ILI9488_BLUE           0x001FU
#define ILI9488_CYAN           0x07FFU
#define ILI9488_MAGENTA        0xF81FU
#define ILI9488_YELLOW         0xFFE0U
#define ILI9488_ORANGE         0xFD20U
#define ILI9488_GRAY           0x8410U
#define ILI9488_DARKGRAY       0x4208U

// Screen Orientations
#define ILI9488_PORTRAIT       0U // 320 x 480
#define ILI9488_LANDSCAPE      1U // 480 x 320
#define ILI9488_PORTRAIT_INV   2U // 320 x 480 flipped
#define ILI9488_LANDSCAPE_INV  3U // 480 x 320 flipped

// Helper Macro: Convert 8-bit (R, G, B) to 16-bit RGB565
#define ILI9488_RGB565(r, g, b) ((uint16_t)((((r) & 0xF8U) << 8) | (((g) & 0xFCU) << 3) | ((b) >> 3)))

/*** Parameters (Per-Instance State) ***/
typedef struct {
    SPI_Handler* spi;
    Atmega324A_GpioRegister* ctrl_gpio;
    uint8_t cs_mask;
    uint8_t dc_mask;
    uint8_t rst_mask;      // 0 if tied to MCU reset
    uint8_t bl_mask;       // 0 if tied to 3.3V/5V

    uint8_t rotation;
    uint16_t width;
    uint16_t height;
} ili9488_par;

/*** V-Table (Shared in Flash) ***/
typedef const struct {
    void (*set_rotation)(ili9488_par* par, uint8_t rotation);
    void (*backlight)(ili9488_par* par, uint8_t on);
    void (*set_window)(ili9488_par* par, uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1);
    void (*fill_screen)(ili9488_par* par, uint16_t rgb565);
    void (*draw_pixel)(ili9488_par* par, uint16_t x, uint16_t y, uint16_t rgb565);
    void (*draw_hline)(ili9488_par* par, uint16_t x, uint16_t y, uint16_t w, uint16_t rgb565);
    void (*draw_vline)(ili9488_par* par, uint16_t x, uint16_t y, uint16_t h, uint16_t rgb565);
    void (*fill_rect)(ili9488_par* par, uint16_t x, uint16_t y, uint16_t w, uint16_t h, uint16_t rgb565);
    void (*draw_rect)(ili9488_par* par, uint16_t x, uint16_t y, uint16_t w, uint16_t h, uint16_t rgb565);
    void (*draw_line)(ili9488_par* par, int16_t x0, int16_t y0, int16_t x1, int16_t y1, uint16_t rgb565);
    void (*draw_circle)(ili9488_par* par, int16_t xc, int16_t yc, int16_t r, uint16_t rgb565);
    void (*draw_char)(ili9488_par* par, uint16_t x, uint16_t y, char c, uint16_t fg, uint16_t bg, uint8_t scale);
    void (*draw_str)(ili9488_par* par, uint16_t x, uint16_t y, const char* s, uint16_t fg, uint16_t bg, uint8_t scale);
    void (*draw_int)(ili9488_par* par, uint16_t x, uint16_t y, int32_t num, uint16_t fg, uint16_t bg, uint8_t scale);
    void (*draw_float)(ili9488_par* par, uint16_t x, uint16_t y, float num, uint8_t decimals, uint16_t fg, uint16_t bg, uint8_t scale);
} ili9488_run;

/*** Multi-Instance Handle ***/
typedef struct {
    ili9488_par par;
    ili9488_run* run;
} ILI9488_Handle;

ILI9488_Handle ili9488_enable(
    Atmega324A_GpioRegister* ctrl_gpio,
    uint8_t cs_bit,
    uint8_t dc_bit,
    uint8_t rst_bit,
    uint8_t bl_bit,
    uint8_t rotation
);

#endif
/*** EOF ***/

