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
#define REG_BASE ((volatile uint8_t*)0x0000)

void reg_panel_draw_grid(ST7789* lcd, uint8_t prev[256]);
static inline uint8_t reg_is_destructive(uint16_t addr);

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

static inline uint8_t reg_is_destructive(uint16_t addr)
{
	/* ATmega324A: skip SPDR (0x4E), UDR0 (0xC6), UDR1 (0xCE) */
	return (addr == 0x004E) || (addr == 0x00C6) || (addr == 0x00CE);
}

void reg_panel_draw_grid(ST7789* lcd, uint8_t prev[256])
{
	/* 16 bytes/row * 14 px/byte = 224 px wide (8 px margin on 240x240)
	   16 rows * 14 px/row        = 224 px tall (8 px margin on 240x240) */
	lcd->run->start(&lcd->par);

	for (uint16_t addr = 0; addr < 256U; addr++) {
		uint8_t val  = reg_is_destructive(addr) ? 0x00U : REG_BASE[addr];
		uint8_t diff = val ^ prev[addr];
		if (!diff) continue;

		uint16_t bx = 8U + ((addr & 0x0FU) * 14U);
		uint16_t by = 8U + ((addr >> 4U)   * 14U);

		for (uint8_t bit = 0; bit < 8U; bit++) {
			uint8_t mask = (uint8_t)(1U << (7U - bit));
			if (diff & mask) {
				/* Color-code regions: GPWR=Cyan, I/O=Amber, Ext I/O=Green */
				uint16_t on_color = (addr < 0x20U) ? ST77XX_CYAN :
				                    (addr < 0x60U) ? ST77XX_ORANGE : ST77XX_GREEN;
				uint16_t color = (val & mask) ? on_color : 0x1082U; /* Dim LED off */

				/* Each bit = 1px wide x 10px tall LED bar */
				lcd->run->fill_rect(&lcd->par, bx + bit, by, 1U, 10U, color);
			}
		}
		prev[addr] = val;
	}

	lcd->run->stop(&lcd->par);
}

/*** EOF ***/

