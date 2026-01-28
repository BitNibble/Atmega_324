/************************************************************************
	MAIN
Author:   <sergio.salazar.santos@gmail.com>
License:  GNU General Public License
Hardware: Atmega 324
Date:     23/01/2026
************************************************************************/
#include "atmega324.h"
#include "st7789.h"

int main(void) {
	ST7789 lcd = st7789_enable(dev(),dev()->spi,NULL);
	
	// TESTING AREA
	lcd.start(&lcd.par);
	
	lcd.draw_pixel(&lcd.par, 80, 120, ST77XX_WHITE);
	_delay_ms(500);
	lcd.draw_pixel(&lcd.par, 90, 120, ST77XX_WHITE);
	_delay_ms(500);
	lcd.draw_pixel(&lcd.par, 100, 120, ST77XX_WHITE);
	_delay_ms(500);
	lcd.draw_pixel(&lcd.par, 120, 120, ST77XX_WHITE);
	_delay_ms(500);
	lcd.fill_screen(&lcd.par, ST77XX_RED);
	_delay_ms(500);
	//lcd.fill_screen(&lcd.par, ST77XX_GREEN);
	//_delay_ms(500);
	//lcd.fill_screen(&lcd.par, ST77XX_BLUE);
	//_delay_ms(500);
	lcd.drawstring8x12(&lcd.par, "Example", 10, 10, ST77XX_WHITE, ST77XX_BLACK);
	_delay_ms(500);
	
	lcd.draw_line(&lcd.par,120,120,220,220,ST77XX_BLACK);
	lcd.draw_line(&lcd.par,120,120,20,220,ST77XX_BLACK);
	lcd.draw_line(&lcd.par,20,220,220,220,ST77XX_BLACK);
	_delay_ms(500);
	lcd.dump_image(&lcd.par, 102, 70, &star36x36[0][0], 36, 36, 0x0001);
	_delay_ms(500);
	lcd.dump_image(&lcd.par, 102, 160, &star36x36[0][0], 36, 36, 0x0001);
	_delay_ms(500);
	
	lcd.drawstring16x24(&lcd.par,"Woque", 10, 110, ST77XX_WHITE, ST77XX_RED);

	while(1){
		
		lcd.drawstring12x16(&lcd.par, "Hello World!!  ", 10, 40, ST77XX_WHITE, ST77XX_RED);
		_delay_ms(3000);
		lcd.drawstring12x16(&lcd.par, "Goodbye World!!", 10, 40, ST77XX_GREEN, ST77XX_RED);
		_delay_ms(3000);
	}
}

/*** EOF ***/

