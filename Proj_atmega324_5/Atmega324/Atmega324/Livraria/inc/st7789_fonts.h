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
extern const uint8_t font24x24[] PROGMEM;
extern const uint8_t star36x36_outline[180] PROGMEM;
extern const uint8_t star36x36_filled[180] PROGMEM;
extern const uint8_t star42x42_filled[252] PROGMEM;

#endif
/*** EOF ***/

