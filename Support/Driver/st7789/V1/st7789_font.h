/*************************************************************************
	ST7789_FONTS
Author:   <sergio.salazar.santos@gmail.com>
License:  GNU General Public License     
Hardware: ST7789
Date:     23/01/2026
************************************************************************/
#ifndef _ST7789_FONTS_H_
	#define _ST7789_FONTS_H_

/*** Library ***/
#include <stdint.h>
#include <inttypes.h>
#include <stddef.h>
#include <avr/pgmspace.h>
/*** For use in STM32 ***/
//#define PROGMEM
//#define pgm_read_byte(addr) (*(const uint8_t*)(addr))
//#define pgm_read_word(addr) (*(const uint16_t*)(addr))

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

typedef struct _t8Font
{
  const uint8_t *table;
  uint16_t Width;
  uint16_t Height;
} s8FONT;

typedef struct _t16Font
{
	const uint16_t *table;
	uint16_t Width;
	uint16_t Height;
} s16FONT;

extern const uint8_t font8x12_Table[] PROGMEM;
extern const uint16_t font16x16_Table[] PROGMEM;
extern const uint8_t font24x24_Table[] PROGMEM;
extern const uint8_t font32x32_Table[] PROGMEM;
extern const uint8_t font48x48_Table[] PROGMEM;
//extern const uint8_t font64x64_Table[] PROGMEM;

extern s8FONT font8x12;
extern s16FONT font16x16;
extern s8FONT font24x24;
extern s8FONT font32x32;
extern s8FONT font48x48;

extern const uint8_t Font5x8_Table[] PROGMEM;
extern const uint8_t Font7x12_Table[] PROGMEM;
extern const uint8_t Font11x16_Table[] PROGMEM;
extern const uint8_t Font14x20_Table[] PROGMEM;
extern const uint8_t Font17x24_Table[] PROGMEM;

extern s8FONT Font5x8;
extern s8FONT Font7x12;
extern s8FONT Font11x16;
extern s8FONT Font14x20;
extern s8FONT Font17x24;

extern const uint8_t star36x36_outline_Table[180] PROGMEM;
extern const uint8_t star36x36_filled_Table[180] PROGMEM;
extern const uint8_t star42x42_filled_Table[252] PROGMEM;

#endif

/*** EOF ***/

