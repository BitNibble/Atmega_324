/*************************************************************************
	ST7789_FONTS
Author:   <sergio.salazar.santos@gmail.com>
License:  GNU General Public License     
Hardware: ST7789
Date:     23/01/2026
************************************************************************/
#ifndef ST7789_FONTS_H
	#define ST7789_FONTS_H

/*** Library ***/
#include <stdint.h>
#include <inttypes.h>
#include <stddef.h>
#include <avr/pgmspace.h>

extern const uint8_t PROGMEM font8x12[];
extern const uint16_t PROGMEM font16x16[];
extern const uint16_t PROGMEM star36x36[36][36];
extern const uint8_t font24x24[] PROGMEM;

#endif
/*** EOF ***/

