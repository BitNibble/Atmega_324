/*************************************************************************
	ST7789
Author:   <sergio.salazar.santos@gmail.com>
License:  GNU General Public License     
Hardware: ST7789
Date:     23/01/2026
************************************************************************/

/*** Library ***/
#include "st7789.h"
//#include "u8g2_fonts.c"
#include <util/delay.h>

/*** Optional X/Y offsets for 240x240 modules ***/
#define ST7789_X_OFFSET 0
#define ST7789_Y_OFFSET 0 //0 ,80, 40

static const uint8_t PROGMEM
generic_st7789[] =  {                // Init commands for 7789 screens
	9,                              //  9 commands in list:
	ST77XX_SWRESET,   ST_CMD_DELAY, //  1: Software reset, no args, w/delay
	150,                          //     ~150 ms delay 
	ST77XX_SLPOUT ,   ST_CMD_DELAY, //  2: Out of sleep mode, no args, w/delay
	10,                          //      10 ms delay
	ST77XX_COLMOD , 1+ST_CMD_DELAY, //  3: Set color mode, 1 arg + delay:
	0x55,                         //     16-bit color
	10,                           //     10 ms delay
	ST77XX_MADCTL , 1,              //  4: Mem access ctrl (directions), 1 arg:
	0x08,                         //     Row/col addr, bottom-top refresh
	ST77XX_CASET  , 4,              //  5: Column addr set, 4 args, no delay:
	0x00,
	0,        //     XSTART = 0
	0,
	240,  //     XEND = 240
	ST77XX_RASET  , 4,              //  6: Row addr set, 4 args, no delay:
	0x00,
	0,             //     YSTART = 0
	320>>8,
	320&0xFF,  //     YEND = 320
	ST77XX_INVON  ,   ST_CMD_DELAY,  //  7: hack
	10,
	ST77XX_NORON  ,   ST_CMD_DELAY, //  8: Normal display on, no args, w/delay
	10,                           //     10 ms delay
	ST77XX_DISPON ,   ST_CMD_DELAY, //  9: Main screen turn on, no args, delay
10 };                          //    10 ms delay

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
	//st7789_start_tx(par);
	/***/
	st7789_start_tx(par);
	st7789_cmd(par, 0x01); // SWRESET
	st7789_end_tx(par);
	
	_delay_ms(150);
	
	st7789_start_tx(par);
	st7789_cmd(par, 0x11); // SLPOUT
	st7789_end_tx(par);
	
	_delay_ms(120);
	
	st7789_start_tx(par);
	st7789_cmd(par, 0x3A); // COLMOD
	st7789_data(par, 0x55); // 0x55, 0x05
	st7789_end_tx(par);

	st7789_start_tx(par);
	st7789_cmd(par, 0x36); // MADCTL
	st7789_data(par, 0x00); // 0x00, 0x08, 0xC0, 0x60
	st7789_end_tx(par);

	// CASET
	st7789_start_tx(par);
	st7789_cmd(par, 0x2A);
	st7789_data(par, 0x00);
	st7789_data(par, 0x00);
	st7789_data(par, 0x00); // 240
	st7789_data(par, 0xEF); 
	st7789_end_tx(par);
	
	// RASET
	st7789_start_tx(par);
	st7789_cmd(par, 0x2B);
	st7789_data(par, 0x00);
	st7789_data(par, 0x00);
	st7789_data(par, 0x00); // 0x01 0x3F V 0x01 0x40 - 320, 0x00 0xEF - 239
	st7789_data(par, 0xEF); 
	st7789_end_tx(par);
	
	st7789_start_tx(par);
	st7789_cmd(par, 0x21); // INVON
	st7789_end_tx(par);

	_delay_ms(10);

	st7789_start_tx(par);
	st7789_cmd(par, 0x13); // NORON
	st7789_end_tx(par);
	
	_delay_ms(10);
	
	/***/
	st7789_start_tx(par);
	st7789_cmd(par, 0x29); // DISPON
	st7789_end_tx(par);
	/***/
	
	_delay_ms(20);
	/***/
	//st7789_end_tx(par);
}

void st7789_sendCommand(ST7789_par* par, uint8_t cmd, const uint8_t* addr, uint8_t numArgs){
	st7789_start_tx(par);
	
	st7789_cmd(par, cmd); // DC low, SPI send
	for(uint8_t i=0; i<numArgs; i++)
		st7789_data(par, pgm_read_byte(addr + i)); 
	
	st7789_end_tx(par);
}

void st7789_displayInit(ST7789_par* par, const uint8_t *addr) {

	uint8_t numCommands, cmd, numArgs;
	uint16_t ms;

	numCommands = pgm_read_byte(addr++); // Number of commands to follow
	while (numCommands--) {              // For each command...
		cmd = pgm_read_byte(addr++);       // Read command
		numArgs = pgm_read_byte(addr++);   // Number of args to follow
		ms = numArgs & ST_CMD_DELAY;       // If hibit set, delay follows args
		numArgs &= ~ST_CMD_DELAY;          // Mask out delay bit
		st7789_sendCommand(par, cmd, addr, numArgs);
		addr += numArgs;

		if (ms) {
			ms = pgm_read_byte(addr++); // Read post-command delay time (ms)
			if (ms == 255)
			ms = 500; // If 255, delay for 500 ms
			for(;ms;ms--){ _delay_ms(1); }
		}
	}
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

void st7789_fill_screen(ST7789_par* par, uint16_t color) {
	for (uint16_t y = 0; y < par->height; y++) {
		for (uint16_t x = 0; x < par->width; x++) {
			st7789_draw_pixel(par, x, y, color);
		}
	}
}

void st7789_set_window(ST7789_par* par, uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1)
{
	U_word w;

	st7789_cmd(par, ST77XX_CASET);
	w = writeHLbyte(x0); st7789_data(par, w.par.h); st7789_data(par, w.par.l);
	w = writeHLbyte(x1); st7789_data(par, w.par.h); st7789_data(par, w.par.l);

	st7789_cmd(par, ST77XX_RASET);
	w = writeHLbyte(y0); st7789_data(par, w.par.h); st7789_data(par, w.par.l);
	w = writeHLbyte(y1); st7789_data(par, w.par.h); st7789_data(par, w.par.l);

	st7789_cmd(par, ST77XX_RAMWR);
	st7789_dc(par, 1); // stay in data mode
}

/***
void st7789_drawChar(ST7789_par* par, uint16_t x, uint16_t y, uint8_t c,
const u8g2_font_t* font, uint16_t fg, uint16_t bg)
{
	// Get bitmap info from U8g2
	uint8_t width = u8g2_font_get_width(c, font);
	uint8_t height = u8g2_font_get_height(c, font);
	const uint8_t* bitmap = u8g2_font_get_bitmap(c, font);

	// Set window on ST7789
	st7789_set_window(par, x, y, x + width - 1, y + height - 1);

	uint16_t totalPixels = width * height;
	uint8_t bitIndex = 0;
	uint8_t byte = 0;

	for (uint16_t i = 0; i < totalPixels; i++) {
		if (bitIndex == 0) {
			byte = *bitmap++; // grab next byte from font bitmap
		}

		uint16_t color = (byte & (0x80 >> bitIndex)) ? fg : bg;

		st7789_spi_tx(par, color >> 8);
		st7789_spi_tx(par, color & 0xFF);

		bitIndex = (bitIndex + 1) & 7; // wrap after 8 bits
	}

	st7789_end_tx(par); // done sending pixels
}

void st7789_drawString(ST7789_par* par, const char* str, uint16_t x, uint16_t y,
const u8g2_font_t* font, uint16_t fg, uint16_t bg) {
	uint16_t cursorX = x;
	uint16_t cursorY = y;

	while (*str) {
		char c = *str++;
		uint8_t w = u8g2_font_get_width(c, font);
		uint8_t h = u8g2_font_get_height(c, font);

		st7789_drawChar(par, cursorX, cursorY, c, font, fg, bg);

		cursorX += w;  // move cursor to the right for the next character
	}
}
***/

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
		.fill_screen = st7789_fill_screen,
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
	// SPI: fclk/2
	spi->spcr0.par.spr = 0;
	spi->spsr0.par.spi2x = 1;
	// fclk / 16
	//spi->spcr0.par.spr = 1;
	//spi->spsr0.par.spi2x = 0;
	// fclk / 128
	//spi->spcr0.par.spr = 3;
	//spi->spsr0.par.spi2x = 0;
	// Hardware reset
	
	st7789_reset(&st.par);

	// Initialization sequence
	st7789_init_seq(&st.par);
	//st7789_displayInit(&st.par, generic_st7789);
	
	U_word color = { .var = 0xFFFF };
	
	st7789_start_tx(&st.par);
	
	st7789_set_window(&st.par, 0, 0, 239, 239);
	for (uint32_t i = 0; i < 240UL * 240; i++) {
		st7789_spi_tx(&st.par, color.par.h);
		st7789_spi_tx(&st.par, color.par.l);
	}
	
	st7789_end_tx(&st.par);

	return st;
}

