/************************************************************************
MAIN — ST7789 Fireworks + Live 32x32 Silicon Die Activity Monitor
************************************************************************/
#include "st7789.h"
#include "lcd.h"
#include <stdlib.h>

#define BG_color ST77XX_BLUE
#define REG_BASE ((volatile uint8_t*)0x0000)

static inline uint8_t reg_is_destructive(uint16_t addr)
{
	return (addr == 0x004E) || (addr == 0x00C6) || (addr == 0x00CE);
}

/* Draws the 32x32 silicon die cells ONLY (leaves CS untouched!) */
void reg_die_draw(ST7789* lcd, uint16_t x0, uint16_t y0)
{
	for (uint16_t addr = 0; addr < 256U; addr++) {
		uint8_t val = reg_is_destructive(addr) ? 0x00U : REG_BASE[addr];
		uint16_t bx = x0 + ((addr & 0x0FU) * 2U);
		uint16_t by = y0 + ((addr >> 4U)   * 2U);

		uint8_t pop = 0;
		for (uint8_t b = 0; b < 8U; b++) { if (val & (1U << b)) pop++; }

		uint16_t color;
		if (pop == 0) {
			color = ST77XX_BLACK;
			} else if (addr < 0x20U) {
			color = (pop > 4) ? ST77XX_WHITE : ST77XX_CYAN;
			} else if (addr < 0x60U) {
			color = (pop > 4) ? ST77XX_YELLOW : ST77XX_ORANGE;
			} else {
			color = (pop > 4) ? ST77XX_CYAN : ST77XX_GREEN;
		}
		lcd->run->fill_rect(&lcd->par, bx, by, 2U, 2U, color);
	}
}

void delay_with_die(ST7789* lcd, uint16_t ms)
{
	for (uint16_t t = 0; t < ms; t += 25U) {
		reg_die_draw(lcd, 4, 4);
		_delay_ms(25);
	}
}

int main(void)
{
	ST7789 lcd = st7789_enable(NULL);
	lcd0_enable(&dev()->gpioc->ddr.var, &dev()->gpioc->pin.var, &dev()->gpioc->port.var);
	lcd0()->printf("DC Motor");

	/* Enable Timer0 & Timer1 so timers tick alongside your graphics */
	dev()->tc0->tccr0b.par.cs0 = 3;
	dev()->tc1->tccr1b.par.cs1 = 4;

	while (1) {
		lcd.run->start(&lcd.par);
		lcd.run->fill_screen(&lcd.par, BG_color);

		/* Draw the 1px gold frame once after clearing screen */
		lcd.run->fill_rect(&lcd.par, 3, 3, 34, 1, ST77XX_GOLD);
		lcd.run->fill_rect(&lcd.par, 3, 36, 34, 1, ST77XX_GOLD);
		lcd.run->fill_rect(&lcd.par, 3, 4, 1, 32, ST77XX_GOLD);
		lcd.run->fill_rect(&lcd.par, 36, 4, 1, 32, ST77XX_GOLD);

		delay_with_die(&lcd, 400);

		lcd.run->draw_line(&lcd.par, 120, 120, 220, 220, ST77XX_BLACK);
		lcd.run->draw_line(&lcd.par, 120, 120, 20, 220, ST77XX_BLACK);
		lcd.run->draw_line(&lcd.par, 20, 220, 220, 220, ST77XX_BLACK);
		delay_with_die(&lcd, 400);

		lcd.run->draw_adjust_bitmap_fg(&lcd.par, star42x42_filled_Table, 98, 70, 42, 42, ST77XX_GOLD);
		delay_with_die(&lcd, 400);

		lcd.run->drawstring(&lcd.par, &Font17x24, "Woque", 10, 110, ST77XX_WHITE, BG_color);
		delay_with_die(&lcd, 400);

		lcd.run->fill_circle_v2(&lcd.par, 180, 130, 30, ST77XX_MAGENTA);
		delay_with_die(&lcd, 400);

		lcd.run->draw_star5(&lcd.par, 200, 200, 30, 15, ST77XX_CYAN);
		delay_with_die(&lcd, 400);

		lcd.run->draw_circle_eq(&lcd.par, 30, 165, 25, ST77XX_ORANGE);
		delay_with_die(&lcd, 400);

		lcd.run->draw_random_circles(&lcd.par, 50);
		delay_with_die(&lcd, 400);

		for (uint8_t repeat = 2; repeat; repeat--) {
			lcd.run->drawstring(&lcd.par, &Font17x24, "Hello World!!  ", 10, 45, ST77XX_WHITE, BG_color);
			delay_with_die(&lcd, 1500);
			lcd.run->drawstring(&lcd.par, &Font17x24, "Bye World!!    ", 10, 45, ST77XX_GREEN, BG_color);
			delay_with_die(&lcd, 1500);
		}

		lcd.run->stop(&lcd.par);
	}
}

/*** EOF ***/

