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

/*** Optional X/Y offsets for 240x240 modules ***/
#define ST7789_X_OFFSET 0
#define ST7789_Y_OFFSET 0 //0 ,80

/*** Internal inline helpers ***/
static inline void st7789_cs(ST7789_par* par, uint8_t val) {
	if(val) par->dev->gpiob->port.var |=  (1 << par->cs_pin);
	else    par->dev->gpiob->port.var &= ~(1 << par->cs_pin);
}

static inline void st7789_dc(ST7789_par* par, uint8_t val) {
	if(val) par->dev->gpiob->port.var |=  (1 << par->dc_pin);
	else    par->dev->gpiob->port.var &= ~(1 << par->dc_pin);
}

static inline void st7789_rst(ST7789_par* par, uint8_t val) {
	if(val) par->dev->gpiob->port.var |=  (1 << par->rst_pin);
	else    par->dev->gpiob->port.var &= ~(1 << par->rst_pin);
}

/*** Reset the display ***/
static inline void st7789_reset(ST7789_par* par) {
	st7789_rst(par, 0); _delay_ms(10); st7789_rst(par, 1);
	_delay_ms(120);
}

static inline void st7789_start_tx(ST7789_par* par) {
	par->dev->gpiob->port.var &= ~(1 << par->cs_pin);
}

static inline void st7789_end_tx(ST7789_par* par) {
	par->dev->gpiob->port.var |= (1 << par->cs_pin);
}

static inline void st7789_spi_tx(ST7789_par* par, uint8_t d) {
	//(void)d;
	par->spi->spdr0.var = d;
	while(!par->spi->spsr0.par.spif);
	(void)par->spi->spdr0.var; // clear SPIF
}

/*** Send a command byte ***/
static inline void st7789_cmd(ST7789_par* par, uint8_t c) {
	st7789_dc(par, 0);
	st7789_spi_tx(par, c);
}

/*** Send a data byte ***/
static inline void st7789_data(ST7789_par* par, uint8_t d) {
	st7789_dc(par, 1);
	st7789_spi_tx(par, d);
}

/*** Initialization sequence ***/
void st7789_init_seq(ST7789_par* par) {
	st7789_start_tx(par);
	st7789_cmd(par, 0x01); // SWRESET
	//st7789_end_tx(par);
	_delay_ms(150);

	//st7789_start_tx(par);
	st7789_cmd(par, 0x11); // SLPOUT
	//st7789_end_tx(par);
	_delay_ms(120);

	//st7789_start_tx(par);
	st7789_cmd(par, 0x36); // MADCTL
	st7789_data(par, 0x00); // 0x00, 0x08, 0xC0, 0x60
	//st7789_end_tx(par);

	//st7789_start_tx(par);
	st7789_cmd(par, 0x3A); // COLMOD
	st7789_data(par, 0x55); // 0x55, 0x05
	//st7789_end_tx(par);
	
	// After COLMOD / MADCTL
	st7789_cmd(par, 0x2A); // CASET
	st7789_data(par, 0x00);
	st7789_data(par, 0x00);
	st7789_data(par, 0x00);
	st7789_data(par, 0xEF); // 239

	st7789_cmd(par, 0x2B); // RASET
	st7789_data(par, 0x00);
	st7789_data(par, 0x00);
	st7789_data(par, 0x01); // 320 high byte
	st7789_data(par, 0x3F); // 320 low byte
	
	//st7789_start_tx(par);
	st7789_cmd(par, 0x21); // INVON
	//st7789_end_tx(par);

	_delay_ms(10);

	//st7789_start_tx(par);
	st7789_cmd(par, 0x13); // NORON
	//st7789_end_tx(par);
	
	_delay_ms(10);

	//st7789_start_tx(par);
	st7789_cmd(par, 0x29); // DISPON
	
	_delay_ms(20);
	st7789_end_tx(par);
	
}

/*** Draw a single pixel ***/
void st7789_draw_pixel(ST7789_par* par, uint16_t x, uint16_t y, uint16_t color) {
	U_word data = writeHLbyte(color);
	
	if(x >= par->width || y >= par->height) return;

	st7789_start_tx(par);

	// Column address (x)
	U_word xs = writeHLbyte(x + ST7789_X_OFFSET);
	U_word xe = writeHLbyte(x + ST7789_X_OFFSET);

	st7789_cmd(par, 0x2A);
	st7789_data(par, xs.par.h);
	st7789_data(par, xs.par.l);
	st7789_data(par, xe.par.h);
	st7789_data(par, xe.par.l);

	// Row address (y)
	U_word ys = writeHLbyte(y + ST7789_Y_OFFSET);
	U_word ye = writeHLbyte(y + ST7789_Y_OFFSET);

	st7789_cmd(par, 0x2B);
	st7789_data(par, ys.par.h);
	st7789_data(par, ys.par.l);
	st7789_data(par, ye.par.h);
	st7789_data(par, ye.par.l);

	// RAM write
	st7789_cmd(par, 0x2C); // RAMWR
	// Send pixel data MSB first
	st7789_data(par, data.par.h);
	st7789_data(par, data.par.l);

	st7789_end_tx(par);
}

/*** Test pin blink for debugging ***/
void st7789_test_pin(ST7789_par* par, uint8_t pin) {
	if(pin >= 8) return;
	for(uint8_t repeat = 0; repeat < 10; repeat++) {
		par->dev->gpiob->port.var |= (1 << pin);
		_delay_ms(200);
		par->dev->gpiob->port.var &= ~(1 << pin);
		_delay_ms(200);
	}
}

/*** Enable ST7789 handler ***/
ST7789 st7789_enable(dev_atmega324* dev, Atmega324SerialPeripherialInterface_TypeDef* spi, uint16_t *fb) {
	ST7789 st = {
		.par = {
			.dev = dev,
			.spi = spi,
			.cs_pin = 4,
			.dc_pin = 3,
			.rst_pin = 2,
			.sda_pin = 5,
			.scl_pin = 7,
			.width = 240,
			.height = 240,
			.fb = fb
		},
		.reset = st7789_reset,
		.start_tx = st7789_start_tx,
		.end_tx = st7789_end_tx,
		.spi_tx = st7789_spi_tx,
		.cmd = st7789_cmd,
		.data = st7789_data,
		.draw_pixel = st7789_draw_pixel,
		.test_pin = st7789_test_pin
	};

	// Configure GPIOs as output
	dev->gpiob->ddr.var |= ((1 << st.par.cs_pin) |
							(1 << st.par.dc_pin) |
	                        (1 << st.par.rst_pin) |
	                        (1 << st.par.sda_pin) |
	                        (1 << st.par.scl_pin));

	// Initial states
	dev->gpiob->port.var |= ((1 << st.par.cs_pin) | (1 << st.par.rst_pin));
	dev->gpiob->port.var &= ~(1 << st.par.dc_pin);

	// Enable SPI as Master
	// SPI: Master, MODE0
	spi->spcr0.var = ((1 << SPE) | (1 << MSTR));
	// SPI: Master, MODE3
	//spi->spcr0.var = ((1 << SPE) | (1 << MSTR) | (1 << CPOL) | (1 << CPHA));

	// Hardware reset
	st7789_reset(&st.par);

	// fclk / 16
	//spi->spcr0.par.spr = 1;
	//spi->spsr0.par.spi2x = 0;
	
	// fclk / 128
	spi->spcr0.par.spr = 3;
	spi->spsr0.par.spi2x = 0;
	
	// Initialization sequence
	st7789_init_seq(&st.par);
	
	// SPI: fclk/8
	//spi->spcr0.par.spr = 0;
	//spi->spsr0.par.spi2x = 1;
	
	st7789_draw_pixel(&st.par, 0, 0, 0xF800); // red
	st7789_draw_pixel(&st.par, 1, 0, 0x07E0); // green
	st7789_draw_pixel(&st.par, 2, 0, 0x001F); // blue
	st7789_draw_pixel(&st.par, 120, 120, 0xFFFF);
	st7789_draw_pixel(&st.par, 120, 120, 0xF800);

	return st;
}

