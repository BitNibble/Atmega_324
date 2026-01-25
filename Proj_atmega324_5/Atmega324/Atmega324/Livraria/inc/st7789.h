/************************************************************************
	ST7789
Author:   <sergio.salazar.santos@gmail.com>
License:  GNU General Public License
Hardware: ST7789
Date:     23/01/2026
************************************************************************/
#ifndef ST7789_H
	#define ST7789_H

/*** Library ***/
#include "atmega324.h"

/*** Define & Macros ***/
#define ST7789_RGB565(r,g,b) \
(((r & 0xF8) << 8) | ((g & 0xFC) << 3) | ((b & 0xF8) >> 3))


typedef struct
{
	dev_atmega324* dev;
	Atmega324SerialPeripherialInterface_TypeDef* spi;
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
typedef struct
{
	ST7789_par par;
	// V-table
	void (*reset)(ST7789_par* par);
	void (*start_tx)(ST7789_par* par);
	void (*end_tx)(ST7789_par* par);
	void (*spi_tx)(ST7789_par* par, uint8_t d);
	void (*cmd)(ST7789_par* par, uint8_t c);
	void (*data)(ST7789_par* par, uint8_t d);
	void (*draw_pixel)(ST7789_par* par, uint16_t x, uint16_t y, uint16_t color);
	void (*test_pin)(ST7789_par* par, uint8_t pin);
}ST7789;

ST7789 st7789_enable(dev_atmega324* dev, Atmega324SerialPeripherialInterface_TypeDef* spi, uint16_t *fb);

void st7789_draw_one_pixel_middle(ST7789_par *par);
void st7789_draw_middle_pixel_atomic(ST7789_par* par);
void st7789_pixel_once(ST7789_par *par);
void st7789_init_minimal_no_cs(ST7789_par *par);
void st7789_draw_middle_pixel_no_cs(ST7789_par *par);
void st7789_draw_one_pixel_raw(ST7789_par *par);


#endif

/*** EOF ***/

