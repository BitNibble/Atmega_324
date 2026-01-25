#include "atmega324.h"
#include "st7789.h"

int main(void) {
	ST7789 lcd = st7789_enable(dev(),dev()->spi,NULL);
	
	// TESTING AREA
	lcd.draw_pixel(&lcd.par, 80, 120, 0); // red
	_delay_ms(500);
	lcd.draw_pixel(&lcd.par, 90, 120, 0); // green
	_delay_ms(500);
	lcd.draw_pixel(&lcd.par, 100, 120, 0); // blue
	_delay_ms(500);
	lcd.draw_pixel(&lcd.par, 120, 120, 0); // white
	_delay_ms(500);
	lcd.fill_screen(&lcd.par, ST77XX_RED);
	_delay_ms(500);
	lcd.fill_screen(&lcd.par, ST77XX_GREEN);
	_delay_ms(500);
	lcd.fill_screen(&lcd.par, ST77XX_BLUE);
	_delay_ms(500);
	

	while(1);
}
