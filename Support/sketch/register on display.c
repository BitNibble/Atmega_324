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
#include <string.h>

#define BG_color ST77XX_BLACK
#define REG_BASE ((volatile uint8_t*)0x0000)

void reg_panel_init(ST7789* lcd, uint8_t prev[256]);
void reg_panel_draw_grid(ST7789* lcd, uint8_t prev[256]);
static inline uint8_t reg_is_destructive(uint16_t addr);

int main(void) {
	ST7789 lcd = st7789_enable(NULL);
	lcd0_enable(&dev()->gpioc->ddr.var, &dev()->gpioc->pin.var, &dev()->gpioc->port.var);
	lcd0()->printf("REG MATRIX 256");

	/* Start Timer0 & Timer1 with prescalers so TCNT0/TCNT1 dance live on screen */
	dev()->tc0->tccr0b.par.cs0 = 3; /* clk/64 */
	dev()->tc1->tccr1b.par.cs1 = 4; /* clk/256 */

	uint8_t prev_regs[256];
	reg_panel_init(&lcd, prev_regs);

	while (1) {
		reg_panel_draw_grid(&lcd, prev_regs);
	}
}

static inline uint8_t reg_is_destructive(uint16_t addr)
{
	/* ATmega324A: skip SPDR (0x4E), UDR0 (0xC6), UDR1 (0xCE) */
	return (addr == 0x004E) || (addr == 0x00C6) || (addr == 0x00CE);
}

/* Draws all 2,048 LEDs once on startup so every '0' bit gets its dim LED background */
void reg_panel_init(ST7789* lcd, uint8_t prev[256])
{
	lcd->run->start(&lcd->par);
	lcd->run->fill_screen(&lcd->par, BG_color);

	for (uint16_t addr = 0; addr < 256U; addr++) {
		uint8_t val = reg_is_destructive(addr) ? 0x00U : REG_BASE[addr];
		uint16_t bx = 8U + ((addr & 0x0FU) * 14U);
		uint16_t by = 8U + ((addr >> 4U)   * 14U);

		for (uint8_t bit = 0; bit < 8U; bit++) {
			uint8_t mask = (uint8_t)(1U << (7U - bit));
			uint16_t on_color = (addr < 0x20U) ? ST77XX_CYAN :
			(addr < 0x60U) ? ST77XX_ORANGE : ST77XX_GREEN;
			uint16_t color = (val & mask) ? on_color : 0x1082U;
			lcd->run->fill_rect(&lcd->par, bx + bit, by, 1U, 10U, color);
		}
		prev[addr] = val;
	}

	lcd->run->stop(&lcd->par);
}

/* Diff-only update: redraws only bits that changed since the previous frame */
void reg_panel_draw_grid(ST7789* lcd, uint8_t prev[256])
{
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
				uint16_t on_color = (addr < 0x20U) ? ST77XX_CYAN :
				(addr < 0x60U) ? ST77XX_ORANGE : ST77XX_GREEN;
				uint16_t color = (val & mask) ? on_color : 0x1082U;
				lcd->run->fill_rect(&lcd->par, bx + bit, by, 1U, 10U, color);
			}
		}
		prev[addr] = val;
	}

	lcd->run->stop(&lcd->par);
}

/*** EOF ***/