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
#include <stdint.h>
#include <inttypes.h>

/*** Define & Macros ***/
#define ST7789_RGB565(r,g,b) \
(((r & 0xF8) << 8) | ((g & 0xFC) << 3) | ((b & 0xF8) >> 3))


typedef struct
{
	dev_atmega324* dev;
	Atmega324SerialPeripherialInterface_TypeDef* spi;
	uint8_t cs_pin;
	uint8_t dc_pin;
	uint8_t rst_pin;
	uint16_t width;
	uint16_t height;
	uint16_t *fb;
}ST7789_par;

/*** Handler ***/
typedef struct
{
	ST7789_par par;
	// V-table
	void (*cmd)(ST7789_par* par, uint8_t c);
	void (*data)(ST7789_par* par, uint8_t d);
}ST7789;

ST7789 st7789_enable(dev_atmega324* dev, Atmega324SerialPeripherialInterface_TypeDef* spi, uint16_t *fb);

#endif

/*** EOF ***/

/******
1º Sequence
2º Scope
	- Library Scope
	- File Scope
	- Function Scope
	- Precedence Scope
3º Pointer and Variable
4º Casting
******/

