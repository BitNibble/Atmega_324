/*************************************************************************
	ST7789
Author:   <sergio.salazar.santos@gmail.com>
License:  GNU General Public License     
Hardware: ST7789
Date:     23/01/2026
************************************************************************/
/*** Library ***/
#include "st7789.h"
#include <util/delay.h>

/*** Procedure and Function declaration ***/
static inline void st7789_init_seq(ST7789_par* par);
static void st7789_reset(ST7789_par* par);
void st7789_cmd(ST7789_par* par, uint8_t c);
void st7789_data(ST7789_par* par, uint8_t d);
void st7789_set_window(ST7789_par* par, uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1);
void st7789_draw_pixel(ST7789_par* par, uint16_t x, uint16_t y, uint16_t rgb565);

/*** Handler ***/
ST7789 st7789_enable(dev_atmega324* dev, Atmega324SerialPeripherialInterface_TypeDef* spi, uint16_t *fb)
{	
	ST7789 setup_st7789 = {
		.par = {
			.dev = dev,
			.spi = spi,
			.cs_pin = 4,
			.dc_pin = 3,
			.rst_pin = 2,
			.width = 240,
			.height = 240,
			.fb = fb
		},
		// V-table
		.cmd = st7789_cmd,
		.data = st7789_data
	};
	
	// SPI init
	spi->spcr0.var = (1 << SPE) |     // SPI enable
					 (1 << MSTR) |    // Master mode
					 (1 << SPR0);     // fck / 16
	spi->spsr0.var = 0;       // no double speed
	
	// GPIO config
	dev->gpiob->ddr.var |= (1 << setup_st7789.par.cs_pin) | 
						  (1 << setup_st7789.par.dc_pin) | 
						  (1 << setup_st7789.par.rst_pin);
						  
	st7789_reset(&setup_st7789.par);
						  
	st7789_init_seq(&setup_st7789.par);
		
	return setup_st7789;
}

/*** Procedure and Function definition ***/
static inline void st7789_cs(ST7789_par* par, uint8_t val) {
	if (val) par->dev->gpiob->port.var |=  (1 << par->cs_pin);
	else     par->dev->gpiob->port.var &= ~(1 << par->cs_pin);
}

static inline void st7789_dc(ST7789_par* par, uint8_t val) {
	if (val) par->dev->gpiob->port.var |=  (1 << par->dc_pin);
	else     par->dev->gpiob->port.var &= ~(1 << par->dc_pin);
}

static inline void st7789_rst(ST7789_par* par, uint8_t val) {
	if (val) par->dev->gpiob->port.var |=  (1 << par->rst_pin);
	else     par->dev->gpiob->port.var &= ~(1 << par->rst_pin);
}

static inline void st7789_begin(ST7789_par* par) {
	st7789_cs(par, 0);
}

static inline void st7789_end(ST7789_par* par) {
	st7789_cs(par, 1);
}

static inline void st7789_spi_tx(ST7789_par* par, uint8_t d) {
	par->spi->spsr0.var;   // read SPSR
	par->spi->spdr0.var;   // read SPDR (optional for clear)
	par->spi->spdr0.var = d;
	while (!par->spi->spsr0.par.spif);
}

static void st7789_reset(ST7789_par* par) {
	st7789_rst(par, 0);
	_delay_ms(10);
	st7789_rst(par, 1);
	_delay_ms(120);
}

void st7789_cmd(ST7789_par* par, uint8_t c) {
	st7789_dc(par, 0);
	st7789_begin(par);
	st7789_spi_tx(par, c);
	st7789_end(par);
}

void st7789_data(ST7789_par* par, uint8_t d) {
	st7789_dc(par, 1);
	st7789_cs(par, 0);
	st7789_spi_tx(par, d);
	st7789_cs(par, 1);
}

static inline void st7789_init_seq(ST7789_par* par) {
	st7789_cmd(par, 0x11);   // sleep out
	_delay_ms(120);

	st7789_cmd(par, 0x36);   // MADCTL
	st7789_data(par, 0x00);

	st7789_cmd(par, 0x3A);   // COLMOD
	st7789_data(par, 0x55);  // RGB565

	st7789_cmd(par, 0x29);   // display on
}

void st7789_set_window(ST7789_par* par, uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1)
{
	st7789_cmd(par, 0x2A); // CASET
	st7789_data(par, x0 >> 8);
	st7789_data(par, x0 & 0xFF);
	st7789_data(par, x1 >> 8);
	st7789_data(par, x1 & 0xFF);

	st7789_cmd(par, 0x2B); // RASET
	st7789_data(par, y0 >> 8);
	st7789_data(par, y0 & 0xFF);
	st7789_data(par, y1 >> 8);
	st7789_data(par, y1 & 0xFF);

	st7789_cmd(par, 0x2C); // RAMWR
}

void st7789_draw_pixel(ST7789_par* par, uint16_t x, uint16_t y, uint16_t rgb565)
{
	if (x >= par->width || y >= par->height) return;

	st7789_set_window(par, x, y, x, y);

	st7789_data(par, rgb565 >> 8);
	st7789_data(par, rgb565 & 0xFF);
}

/*** EOF ***/

