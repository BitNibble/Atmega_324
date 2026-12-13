/************************************************************************
MAIN
Author:   <sergio.salazar.santos@gmail.com>
License:  GNU General Public License
Hardware: Atmega 324
Date:     23/01/2026
************************************************************************/
#include "st7789.h"
#include "lcd.h"
#include <stdlib.h>

#define BG_color ST77XX_BLUE

int main(void) {
	ST7789 lcd = st7789_enable(NULL);
	lcd0_enable(&dev()->gpioc->ddr.var,&dev()->gpioc->pin.var,&dev()->gpioc->port.var);
	lcd0()->printf("DC Motor");
	
	while(1){
		
		// TESTING AREA
		lcd.run->start(&lcd.par);
		
		lcd.run->draw_pixel(&lcd.par, 80, 120, ST77XX_WHITE);
		_delay_ms(500);
		lcd.run->draw_pixel(&lcd.par, 90, 120, ST77XX_WHITE);
		_delay_ms(500);
		lcd.run->draw_pixel(&lcd.par, 100, 120, ST77XX_WHITE);
		_delay_ms(500);
		lcd.run->draw_pixel(&lcd.par, 120, 120, ST77XX_WHITE);
		_delay_ms(500);
		lcd.run->fill_screen(&lcd.par, ST77XX_GREEN);
		_delay_ms(500);
		lcd.run->fill_screen(&lcd.par, ST77XX_RED);
		_delay_ms(500);
		lcd.run->fill_screen(&lcd.par, BG_color);
		_delay_ms(500);
		
		//lcd.run->draw_adjust_bitmap_fg(&lcd.par, &font24x24[('B'- 32) * _glyph_size_bytes(24, 24)], 80, 80, 24, 24, ST77XX_GOLD);
		//_delay_ms(500);
		
		lcd.run->draw_line(&lcd.par,120,120,220,220,ST77XX_BLACK);
		lcd.run->draw_line(&lcd.par,120,120,20,220,ST77XX_BLACK);
		lcd.run->draw_line(&lcd.par,20,220,220,220,ST77XX_BLACK);
		_delay_ms(500);
		
		lcd.run->draw_adjust_bitmap_fg(&lcd.par, star42x42_filled_Table, 98, 70, 42, 42, ST77XX_GOLD);
		_delay_ms(500);
		
		lcd.run->drawstring(&lcd.par, &Font17x24, "Woque", 10, 110, ST77XX_WHITE, BG_color);
		_delay_ms(500);
		lcd.run->fill_circle_v2(&lcd.par, 180, 130, 30, ST77XX_MAGENTA);
		_delay_ms(500);
		lcd.run->draw_star5(&lcd.par, 200, 200, 30, 15, ST77XX_CYAN);
		_delay_ms(500);
		lcd.run->draw_circle_eq(&lcd.par, 30, 165, 25, ST77XX_ORANGE);
		_delay_ms(500);
		lcd.run->draw_line_eq(&lcd.par, 1, 0, 130, 185, ST77XX_WHITE);
		_delay_ms(500);
		
		lcd.run->draw_random_circles(&lcd.par, 50);
		
		_delay_ms(500);
		
		lcd.run->draw_adjust_bitmap_fg(&lcd.par, star42x42_filled_Table, 50, 190, 42, 42, ST77XX_GOLD);
		
		for(uint8_t repeat=2; repeat; repeat--){
			lcd.run->drawstring(&lcd.par, &Font17x24, "Hello World!!  ", 10, 40, ST77XX_WHITE, BG_color);
			_delay_ms(3000);
			lcd.run->drawstring(&lcd.par, &Font17x24, "Bye World!!", 10, 40, ST77XX_GREEN, BG_color);
			_delay_ms(3000);
		}
	}
}

/*** EOF ***/

