/************************************************************************
	ST7789
Author:   <sergio.salazar.santos@gmail.com>
License:  GNU General Public License
Hardware: ST7789
Date:     23/01/2026
Comment:
	Using Adafruit defines
************************************************************************/
#ifndef ST7789_H
	#define ST7789_H

/*** Library ***/
#include "atmega324.h"
#include "st7789_fonts.h"
#include <math.h>

/*** Define & Macros ***/
#define ST_CMD_DELAY 0x80 // special signifier for command lists

#define ST77XX_NOP 0x00
#define ST77XX_SWRESET 0x01
#define ST77XX_RDDID 0x04
#define ST77XX_RDDST 0x09

#define ST77XX_SLPIN 0x10
#define ST77XX_SLPOUT 0x11
#define ST77XX_PTLON 0x12
#define ST77XX_NORON 0x13

#define ST77XX_INVOFF 0x20
#define ST77XX_INVON 0x21
#define ST77XX_DISPOFF 0x28
#define ST77XX_DISPON 0x29
#define ST77XX_CASET 0x2A
#define ST77XX_RASET 0x2B
#define ST77XX_RAMWR 0x2C
#define ST77XX_RAMRD 0x2E

#define ST77XX_PTLAR 0x30
#define ST77XX_TEOFF 0x34
#define ST77XX_TEON 0x35
#define ST77XX_MADCTL 0x36
#define ST77XX_COLMOD 0x3A

#define ST77XX_MADCTL_MY 0x80
#define ST77XX_MADCTL_MX 0x40
#define ST77XX_MADCTL_MV 0x20
#define ST77XX_MADCTL_ML 0x10
#define ST77XX_MADCTL_RGB 0x00

#define ST77XX_RDID1 0xDA
#define ST77XX_RDID2 0xDB
#define ST77XX_RDID3 0xDC
#define ST77XX_RDID4 0xDD

// Some ready-made 16-bit ('565') color settings:
#define ST77XX_BLACK 0x0000
#define ST77XX_WHITE 0xFFFF
#define ST77XX_RED 0xF800
#define ST77XX_GREEN 0x07E0
#define ST77XX_BLUE 0x001F
#define ST77XX_CYAN 0x07FF
#define ST77XX_MAGENTA 0xF81F
#define ST77XX_YELLOW 0xFFE0
#define ST77XX_ORANGE 0xFC00
#define ST77XX_GOLD 0xFFD0

#define ST7789_RGB565(r,g,b) (((r & 0xF8) << 8) | ((g & 0xFC) << 3) | ((b & 0xF8) >> 3))

typedef struct
{
	dev_atmega324* const dev;
	Atmega324SerialPeripherialInterface_TypeDef* const spi;
	const uint8_t cs_pin;
	const uint8_t dc_pin;
	const uint8_t rst_pin;
	const uint8_t sda_pin;
	const uint8_t scl_pin;
	const uint16_t width;
	const uint16_t height;
	uint16_t *fb;
}ST7789_par;

/*** Handler ***/
typedef struct ST7789
{
	ST7789_par par;
	// V-table
	void (*reset)(ST7789_par* par);
	void (*start)(ST7789_par* par);
	void (*stop)(ST7789_par* par);
	void (*spi_tx)(ST7789_par* par, uint8_t d);
	void (*cmd)(ST7789_par* par, uint8_t c);
	void (*data)(ST7789_par* par, uint8_t d);
	void (*draw_pixel)(ST7789_par* par, uint16_t x, uint16_t y, uint16_t color);
	void (*fill_screen)(ST7789_par* par, uint16_t color);
	void (*drawfont8x12)( ST7789_par *par, char c, uint16_t x, uint16_t y, uint16_t fg, uint16_t bg);
	void (*drawstring8x12)(ST7789_par* par, const char* str, uint16_t x, uint16_t y, uint16_t fg, uint16_t bg);
	void (*drawfont16x16)(ST7789_par* par, char c, uint16_t x, uint16_t y, uint16_t fg, uint16_t bg);
	void (*drawstring12x16)(ST7789_par* par, const char* str, uint16_t x, uint16_t y, uint16_t fg, uint16_t bg);
	void (*drawfont24x24)( ST7789_par* par, char c, uint16_t x, uint16_t y, uint16_t fg, uint16_t bg );
	void (*drawstring16x24)( ST7789_par* par, const char* str, uint16_t x, uint16_t y, uint16_t fg, uint16_t bg );
	void (*draw_line)(ST7789_par* par, int x0, int y0, int x1, int y1, uint16_t color);
	void (*draw_line_eq)(ST7789_par* par, float m, float b, int x_start, int x_end, uint16_t color);
	void (*draw_circle)( ST7789_par* par, int x0, int y0, int r, uint16_t color );
	void (*draw_circle_eq)(ST7789_par* par, int cx, int cy, int r, uint16_t color);
	void (*fill_circle_v1)( ST7789_par* par, int x0, int y0, int r, uint16_t color );
	void (*fill_circle_v2)( ST7789_par* par, int x0, int y0, int r, uint16_t color );
	void (*draw_random_circles)(struct ST7789* st7789, uint8_t num);
	void (*draw_star5)( ST7789_par* par, int cx, int cy, int r_outer, int r_inner, uint16_t color );
	void (*draw_bitmap_fg)(ST7789_par* par, const uint8_t* bitmap, uint16_t x0, uint16_t y0, uint16_t w, uint16_t h,uint16_t fg_color);
	void (*dump_buffer)(ST7789_par* par, const uint16_t* buf, uint16_t bw, uint16_t bh, uint16_t x0, uint16_t y0, uint16_t transparent);
	void (*dump_image)( ST7789_par* par, uint16_t x0, uint16_t y0, const uint16_t *img, uint16_t w, uint16_t h, uint16_t transparent );
	void (*test_pin)(ST7789_par* par, uint8_t pin);
}ST7789;

ST7789 st7789_enable(dev_atmega324* dev, Atmega324SerialPeripherialInterface_TypeDef* spi, uint16_t *fb);

#endif
/*** EOF ***/

