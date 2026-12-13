/*************************************************************************
ST7789
Author:   <sergio.salazar.santos@gmail.com>
License:  GNU General Public License
Hardware: ST7789 on Atmega324A
Date:     23/01/2026
*************************************************************************/

/*** Library ***/
#include "st7789.h"
#include <stdlib.h>
#include <math.h>

/*** Define & Macros ***/
// Optional X/Y offsets for 240x240 modules
#define ST7789_X_OFFSET 0
#define ST7789_Y_OFFSET 0

#define ST_CMD_DELAY 0x80 // special signifier for command lists

#define ST77XX_NOP 0x00
#define ST77XX_SWRESET 0x01
#define ST77XX_RDDID 0x04
#define ST77XX_RDDST 0x09

#define ST77XX_SLPIN 0x10
#define ST77XX_SLPOUT 0x11
#define ST77XX_PTLON 0x12
#define ST77XX_NORON 0x13

#define ST77XX_INVOFF 0x20
#define ST77XX_INVON 0x21
#define ST77XX_DISPOFF 0x28
#define ST77XX_DISPON 0x29
#define ST77XX_CASET 0x2A
#define ST77XX_RASET 0x2B
#define ST77XX_RAMWR 0x2C
#define ST77XX_RAMRD 0x2E

#define ST77XX_PTLAR 0x30
#define ST77XX_TEOFF 0x34
#define ST77XX_TEON 0x35
#define ST77XX_MADCTL 0x36
#define ST77XX_COLMOD 0x3A

#define ST77XX_MADCTL_MY 0x80
#define ST77XX_MADCTL_MX 0x40
#define ST77XX_MADCTL_MV 0x20
#define ST77XX_MADCTL_ML 0x10
#define ST77XX_MADCTL_RGB 0x00

#define ST77XX_RDID1 0xDA
#define ST77XX_RDID2 0xDB
#define ST77XX_RDID3 0xDC
#define ST77XX_RDID4 0xDD

/*** Procedure and Function Definition ***/
// Returns the next multiple of 8 >= width
uint16_t _pad_width8(uint16_t width){
	return (width + 7) & ~7;
}

uint16_t _glyph_size_bytes(uint16_t width, uint16_t height){
	return ((width + 7) / 8) * height;
}

static inline void st7789_cs(ST7789_par* par, uint8_t val) {
	if(val) dev()->gpiob->port.var |=  (1 << par->cs_pin);
	else    dev()->gpiob->port.var &= ~(1 << par->cs_pin);
}

static inline void st7789_dc(ST7789_par* par, uint8_t val) {
	if(val) dev()->gpiob->port.var |=  (1 << par->dc_pin);
	else    dev()->gpiob->port.var &= ~(1 << par->dc_pin);
}

static inline void st7789_rst(ST7789_par* par, uint8_t val) {
	if(val) dev()->gpiob->port.var |=  (1 << par->rst_pin);
	else    dev()->gpiob->port.var &= ~(1 << par->rst_pin);
}

// Reset the display
static void st7789_reset(ST7789_par* par) {
	st7789_rst(par, 0); _delay_ms(10); st7789_rst(par, 1);
	_delay_ms(120);
}

static void st7789_start(ST7789_par* par) {
	dev()->gpiob->port.var &= ~(1 << par->cs_pin);
}

static void st7789_stop(ST7789_par* par) {
	dev()->gpiob->port.var |= (1 << par->cs_pin);
}

static inline void st7789_spi_tx(uint8_t d) {
	uint16_t timeout;
	dev()->spi->spdr.var = d;
	for(timeout = 650;!dev()->spi->spsr.par.spif && timeout;timeout--);
	(void)dev()->spi->spdr.var;
}

static inline void st7789_spi_flush(void)
{
	uint16_t timeout = 1000;
	//while (!(SPSR0 & (1 << SPIF))) {
	while (!(dev()->spi->spsr.par.spif)) {
		if (--timeout == 0) {
			break;
		}
	}
	uint8_t dummy = SPSR0;
	dummy = SPDR0;
	(void)dummy;
}

// Send a command byte
static inline void st7789_cmd(ST7789_par* par, uint8_t c) {
	st7789_dc(par, 0);
	st7789_spi_tx(c);
}

// Send a data byte
static inline void st7789_data(ST7789_par* par, uint8_t d) {
	st7789_dc(par, 1);
	st7789_spi_tx(d);
}

static void st7789_set_caset(ST7789_par* par, uint16_t x0, uint16_t x1)
{
	U_dbyte w;
	
	st7789_cmd(par, ST77XX_CASET);
	w = writeHLbyte(x0 + ST7789_X_OFFSET); st7789_data(par, w.par.h); st7789_data(par, w.par.l);
	w = writeHLbyte(x1 + ST7789_X_OFFSET); st7789_data(par, w.par.h); st7789_data(par, w.par.l);
}

static void st7789_set_raset(ST7789_par* par, uint16_t y0, uint16_t y1)
{
	U_dbyte w;

	st7789_cmd(par, ST77XX_RASET);
	w = writeHLbyte(y0 + ST7789_Y_OFFSET); st7789_data(par, w.par.h); st7789_data(par, w.par.l);
	w = writeHLbyte(y1 + ST7789_Y_OFFSET); st7789_data(par, w.par.h); st7789_data(par, w.par.l);
}

// Initialization sequence
static void st7789_init_seq(ST7789_par* par) {
	st7789_start(par);
	/***/
	//st7789_start(par);
	st7789_cmd(par, ST77XX_SWRESET); // SWRESET
	st7789_stop(par);
	
	_delay_ms(150);
	
	st7789_start(par);
	st7789_cmd(par, ST77XX_SLPOUT); // SLPOUT
	st7789_stop(par);
	
	_delay_ms(120);
	
	st7789_start(par);
	st7789_cmd(par, ST77XX_COLMOD); // COLMOD
	st7789_data(par, 0x55); // 0x55, 0x05
	//st7789_stop(par);

	//st7789_start(par);
	st7789_cmd(par, 0x36); // MADCTL
	st7789_data(par, 0x00); // 0x00, 0x08, 0xC0, 0x60
	//st7789_stop(par);

	// CASET
	//st7789_start(par);
	st7789_set_caset(par, 0x0000, 0x00EF);
	//st7789_stop(par);
	
	// RASET
	//st7789_start(par);
	st7789_set_raset(par, 0x0000, 0x00EF);
	//st7789_stop(par);
	
	//st7789_start(par);
	st7789_cmd(par, ST77XX_INVON); // INVON
	//st7789_stop(par);

	_delay_ms(10);

	//st7789_start(par);
	st7789_cmd(par, ST77XX_NORON); // NORON
	//st7789_stop(par);
	
	_delay_ms(10);
	
	/***/
	//st7789_start(par);
	st7789_cmd(par, ST77XX_DISPON); // DISPON
	//st7789_stop(par);
	/***/
	
	_delay_ms(20);
	/***/
	st7789_stop(par);
}

static void st7789_set_window(ST7789_par* par, uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1)
{
	st7789_set_caset(par, x0, x1);

	st7789_set_raset(par, y0, y1);

	st7789_cmd(par, ST77XX_RAMWR);
}

static void st7789_shift_pixel(ST7789_par* par, uint16_t color) {
	U_dbyte data = { .var = color };
	// Send pixel data MSB first
	st7789_data(par, data.par.h);
	st7789_data(par, data.par.l);
}

// Draw a single pixel
static void st7789_draw_pixel(ST7789_par* par, uint16_t x, uint16_t y, uint16_t color) {
	
	if(x >= par->width || y >= par->height) return;

	st7789_set_window(par, x, y, x, y);
	// Send pixel data MSB first
	st7789_shift_pixel(par, color);
}

static void st7789_fill_pixels(ST7789_par* par, uint16_t color) {
	for (uint16_t y = 0; y < par->height; y++) {
		for (uint16_t x = 0; x < par->width; x++) {
			st7789_draw_pixel(par, x, y, color);
		}
	}
}

static void st7789_fill_screen(ST7789_par* par, uint16_t color){
	st7789_set_window(par, 0, 0, 239, 239);
	for (uint32_t i = 0; i < 240UL * 240; i++) {
		st7789_shift_pixel(par, color);
	}
}

static void st7789_draw_byte_bits(ST7789_par* par, uint8_t byte, uint16_t fg, uint16_t bg){
	U_dbyte FG = { .var = fg };
	U_dbyte BG = { .var = bg };
	U_byte BYTE = { .var = byte };
	if(BYTE.par.bit7){st7789_data(par, FG.par.h);st7789_data(par, FG.par.l);}else{st7789_data(par, BG.par.h);st7789_data(par, BG.par.l);}
	if(BYTE.par.bit6){st7789_data(par, FG.par.h);st7789_data(par, FG.par.l);}else{st7789_data(par, BG.par.h);st7789_data(par, BG.par.l);}
	if(BYTE.par.bit5){st7789_data(par, FG.par.h);st7789_data(par, FG.par.l);}else{st7789_data(par, BG.par.h);st7789_data(par, BG.par.l);}
	if(BYTE.par.bit4){st7789_data(par, FG.par.h);st7789_data(par, FG.par.l);}else{st7789_data(par, BG.par.h);st7789_data(par, BG.par.l);}
	if(BYTE.par.bit3){st7789_data(par, FG.par.h);st7789_data(par, FG.par.l);}else{st7789_data(par, BG.par.h);st7789_data(par, BG.par.l);}
	if(BYTE.par.bit2){st7789_data(par, FG.par.h);st7789_data(par, FG.par.l);}else{st7789_data(par, BG.par.h);st7789_data(par, BG.par.l);}
	if(BYTE.par.bit1){st7789_data(par, FG.par.h);st7789_data(par, FG.par.l);}else{st7789_data(par, BG.par.h);st7789_data(par, BG.par.l);}
	if(BYTE.par.bit0){st7789_data(par, FG.par.h);st7789_data(par, FG.par.l);}else{st7789_data(par, BG.par.h);st7789_data(par, BG.par.l);}
}

void st7789_draw_bits_fast_v1(ST7789_par* par, uint8_t byte, uint8_t n_bits, uint16_t fg, uint16_t bg) {
	U_dbyte FG = { .var = fg };
	U_dbyte BG = { .var = bg };

	for(int i = 0; i < n_bits; i++) {
		uint8_t bit = 7 - i;
		if(byte & (1 << bit)) {
			st7789_data(par, FG.par.h);
			st7789_data(par, FG.par.l);
			} else {
			st7789_data(par, BG.par.h);
			st7789_data(par, BG.par.l);
		}
	}
}

static inline void st7789_draw_bits_fast(ST7789_par* par, uint8_t byte, uint8_t n_bits, uint16_t fg, uint16_t bg) {
	U_dbyte FG = { .var = fg };
	U_dbyte BG = { .var = bg };

	for (uint8_t mask = 0x80; n_bits; n_bits--, mask >>= 1) {
		if (byte & mask) {
			st7789_data(par, FG.par.h);
			st7789_data(par, FG.par.l);
		} else {
			st7789_data(par, BG.par.h);
			st7789_data(par, BG.par.l);
		}
	}
}

static void st7789_drawfont( ST7789_par* par, const s8FONT* font, char c, uint16_t x, uint16_t y, uint16_t fg, uint16_t bg ){
	const uint8_t first = 32;

	const uint8_t read_byte = font->Width / BYTE_BITS;
	uint8_t tmp = read_byte; (void)tmp;
	const uint8_t line_remainder = font->Width % BYTE_BITS;
	if(line_remainder){ tmp += 1; }
	/*** BYTES PER LINE ***/
	const uint8_t line_byte = tmp;
	//const uint8_t line_byte = font.Height / BYTE_BITS;

	if(c < first || c > 126) return;

	uint16_t base = (c - first) * font->Height * line_byte;

	uint16_t w = font->Width;
	uint16_t h = font->Height;
	if(x + w > par->width)  w = par->width - x;
	if(y + h > par->height) h = par->height - y;

	st7789_set_window(par, x, y, x + w - 1, y + h - 1);

	for(uint8_t row = 0; row < h; row++) {
		uint8_t b = 0;
		for( ; b < read_byte; b++) {
			uint32_t memory_address = base + (line_byte * row) + b;
			uint8_t data_byte = pgm_read_byte(&font->table[memory_address]);
			//st7789_draw_bits_fast(par, data_byte, BYTE_BITS, fg, bg);
			st7789_draw_byte_bits(par, data_byte, fg, bg);
		}
		if(line_remainder > 0) {
			uint32_t memory_address = base + (line_byte * row) + b;
			uint8_t data_byte = pgm_read_byte(&font->table[memory_address]);
			st7789_draw_bits_fast(par, data_byte, line_remainder, fg, bg);
		}
	}
	st7789_spi_flush();
}

static void st7789_drawstring( ST7789_par* par, const s8FONT* font, const char* str, uint16_t x, uint16_t y, uint16_t fg, uint16_t bg )
{
	uint16_t cursorX = x;
	while(*str){
		char c = *str++;
		st7789_drawfont(par, font, c, cursorX, y, fg, bg);
		cursorX += font->Width;
		if(cursorX + font->Width > par->width) break;
	}
}

static void st7789_drawstring_size( ST7789_par* par, const s8FONT* font, const char* str, uint16_t x, uint16_t y, uint16_t fg, uint16_t bg, uint16_t size )
{
	uint16_t cursorX = x;  char c;
	while(size){
		if(*str){ c = *str++; }else{ c = ' '; } size--;
		st7789_drawfont(par, font, c, cursorX, y, fg, bg);
		cursorX += font->Width;
		if(cursorX + font->Width > par->width) break;
	}
}

static void st7789_drawfont8x12(ST7789_par* par, char c, uint16_t x, uint16_t y, uint16_t fg, uint16_t bg)
{
	const uint8_t first  = 32;   // first ASCII in font
	const uint8_t glyph_width  = 8;
	const uint8_t glyph_height = 12;

	if(c < first || c > 126) return;      // ignore out-of-range chars

	uint16_t base = (c - first) * glyph_height;

	// Local copies for bounds checking
	uint16_t w = glyph_width;
	uint16_t h = glyph_height;
	if(x + w > par->width)  w = par->width - x;
	if(y + h > par->height) h = par->height - y;

	st7789_set_window(par, x, y, x + w - 1, y + h - 1);
	
	for(uint8_t row = 0; row < h; row++)
	{
		uint8_t bits = pgm_read_byte(&font8x12_Table[base + row]); // <-- must use &font8x12[index]!
		st7789_draw_byte_bits(par, bits, fg, bg);
	}
}

static void st7789_drawstring8x12(ST7789_par* par, const char* str, uint16_t x, uint16_t y, uint16_t fg, uint16_t bg)
{
	uint16_t cursorX = x;
	uint16_t cursorY = y;

	while (*str) {
		char c = *str++;

		// Draw the character
		st7789_drawfont8x12(par, c, cursorX, cursorY, fg, bg);

		// Advance cursor
		cursorX += 8;  // width of font8x12

		// Optional: wrap if it goes off the edge
		if (cursorX + 8 > par->width) {
			cursorX = 0;
			cursorY += 12; // height of font8x12
		}

		// Optional: stop if we go off the bottom
		if (cursorY + 12 > par->height) break;
	}
}

static void st7789_drawfont16x16(ST7789_par* par, char c, uint16_t x, uint16_t y, uint16_t fg, uint16_t bg)
{
	const uint8_t first  = 32;
	const uint8_t glyph_width  = 16;
	const uint8_t glyph_height = 16;

	if(c < first || c > 126) return;

	uint16_t base = (c - first) * glyph_height;
	
	// Local copies for bounds checking
	uint16_t w = glyph_width;
	uint16_t h = glyph_height;
	if(x + w > par->width)  w = par->width - x;
	if(y + h > par->height) h = par->height - y;

	st7789_set_window(par, x, y, x + w - 1, y + h - 1);

	for(uint8_t row = 0; row < h; row++) {
		U_dbyte bits = { .var = pgm_read_word(&font16x16_Table[base + row]) };
		st7789_draw_byte_bits(par, bits.par.h, fg, bg);
		st7789_draw_byte_bits(par, bits.par.l, fg, bg);
	}
}

static void st7789_drawstring12x16(ST7789_par* par, const char* str, uint16_t x, uint16_t y, uint16_t fg, uint16_t bg)
{
	uint16_t cursorX = x;
	while(*str) {
		char c = *str++;
		st7789_drawfont16x16(par, c, cursorX, y, fg, bg);
		cursorX += 12; // fixed spacing
		if(cursorX + 12 > par->width) break;
	}
}

static void st7789_drawfont24x24( ST7789_par* par, char c, uint16_t x, uint16_t y, uint16_t fg, uint16_t bg ){
	const uint8_t first = 32;
	const uint8_t glyph_w = 24;
	const uint8_t glyph_h = 24;

	if(c < first || c > 126) return;

	uint16_t base = (c - first) * glyph_h * 3;

	uint16_t w = glyph_w;
	uint16_t h = glyph_h;
	if(x + w > par->width)  w = par->width - x;
	if(y + h > par->height) h = par->height - y;

	st7789_set_window(par, x, y, x + w - 1, y + h - 1);

	for(uint8_t row = 0; row < h; row++) {
		uint8_t b2 = pgm_read_byte(&font24x24_Table[base + row*3 + 0]);
		uint8_t b1 = pgm_read_byte(&font24x24_Table[base + row*3 + 1]);
		uint8_t b0 = pgm_read_byte(&font24x24_Table[base + row*3 + 2]);

		st7789_draw_byte_bits(par, b2, fg, bg);
		st7789_draw_byte_bits(par, b1, fg, bg);
		st7789_draw_byte_bits(par, b0, fg, bg);
	}
}

static void st7789_drawstring16x24( ST7789_par* par, const char* str, uint16_t x, uint16_t y, uint16_t fg, uint16_t bg ){
	uint16_t cursorX = x;

	while(*str){
		char c = *str++;
		st7789_drawfont24x24(par, c, cursorX, y, fg, bg);
		cursorX += 16;

		if(cursorX + 16 > par->width) break;
	}
}

static void st7789_draw_line(ST7789_par* par, int x0, int y0, int x1, int y1, uint16_t color)
{
	int dx = abs(x1 - x0);
	int sx = x0 < x1 ? 1 : -1;
	int dy = -abs(y1 - y0);
	int sy = y0 < y1 ? 1 : -1;
	int err = dx + dy; // error term

	while (1) {
		st7789_draw_pixel(par, x0, y0, color); // draw the pixel
		if (x0 == x1 && y0 == y1) break;
		int e2 = 2 * err;
		if (e2 >= dy) { err += dy; x0 += sx; } // move in x
		if (e2 <= dx) { err += dx; y0 += sy; } // move in y
	}
}

// Draw line using y = m*x + b
static void st7789_draw_line_eq(ST7789_par* par, float m, float b, int x_start, int x_end, uint16_t color){
	if(x_end < x_start) {
		// swap to ensure x_start <= x_end
		int tmp = x_start; x_start = x_end; x_end = tmp;
	}

	for(int x = x_start; x <= x_end; x++) {
		float y_f = (par->height - 1) - m * x + b;
		
		int y = (int)(y_f + 0.5f); // round to nearest integer

		if(x < 0 || x >= (int)par->width) continue;
		if(y < 0 || y >= (int)par->height) continue;

		st7789_draw_pixel(par, x, y, color);
	}
}

static void st7789_draw_circle( ST7789_par* par, int x0, int y0, int r, uint16_t color ){
	if(r <= 0) return;

	int x = r;
	int y = 0;
	int err = 1 - x;

	while(x >= y) {
		st7789_draw_pixel(par, x0 + x, y0 + y, color);
		st7789_draw_pixel(par, x0 + y, y0 + x, color);
		st7789_draw_pixel(par, x0 - y, y0 + x, color);
		st7789_draw_pixel(par, x0 - x, y0 + y, color);
		st7789_draw_pixel(par, x0 - x, y0 - y, color);
		st7789_draw_pixel(par, x0 - y, y0 - x, color);
		st7789_draw_pixel(par, x0 + y, y0 - x, color);
		st7789_draw_pixel(par, x0 + x, y0 - y, color);

		y++;

		if(err < 0) {
			err += 2*y + 1;
			} else {
			x--;
			err += 2*(y - x) + 1;
		}
	}
}

// Draw circle in real time using equation y = sqrt(r^2 - x^2)
static void st7789_draw_circle_eq(ST7789_par* par, int cx, int cy, int r, uint16_t color){
	for (int x = 0; x <= r; x++) {
		int y = (int)(sqrt(r*r - x*x) + 0.5f); // round to nearest integer

		// plot all 8 symmetric points
		st7789_draw_pixel(par, cx + x, cy + y, color);
		st7789_draw_pixel(par, cx - x, cy + y, color);
		st7789_draw_pixel(par, cx + x, cy - y, color);
		st7789_draw_pixel(par, cx - x, cy - y, color);

		st7789_draw_pixel(par, cx + y, cy + x, color);
		st7789_draw_pixel(par, cx - y, cy + x, color);
		st7789_draw_pixel(par, cx + y, cy - x, color);
		st7789_draw_pixel(par, cx - y, cy - x, color);
	}
}

static void st7789_fill_circle_v1( ST7789_par* par, int x0, int y0, int r, uint16_t color ){
	if(r <= 0) return;

	int x = r;
	int y = 0;
	int err = 1 - x;

	while(x >= y) {
		st7789_draw_line(par, x0 - x, y0 + y, x0 + x, y0 + y, color);
		st7789_draw_line(par, x0 - y, y0 + x, x0 + y, y0 + x, color);
		st7789_draw_line(par, x0 - x, y0 - y, x0 + x, y0 - y, color);
		st7789_draw_line(par, x0 - y, y0 - x, x0 + y, y0 - x, color);

		y++;

		if(err < 0) {
			err += 2*y + 1;
			} else {
			x--;
			err += 2*(y - x) + 1;
		}
	}
}

static void st7789_fill_circle_v2( ST7789_par* par, int x0, int y0, int r, uint16_t color ){
	int x = r;
	int y = 0;
	int err = 1 - x;

	while(x >= y) {
		st7789_draw_line(par, x0 + x, y0 - y, x0 + x, y0 + y, color);
		st7789_draw_line(par, x0 - x, y0 - y, x0 - x, y0 + y, color);
		st7789_draw_line(par, x0 + y, y0 - x, x0 + y, y0 + x, color);
		st7789_draw_line(par, x0 - y, y0 - x, x0 - y, y0 + x, color);

		y++;

		if(err < 0) {
			err += 2*y + 1;
			} else {
			x--;
			err += 2*(y - x) + 1;
		}
	}
}

static void draw_random_circles(ST7789_par* par, uint8_t num){
	for(int i = 0; i < num; i++) {
		// Random position
		int x = rand() % par->width;
		int y = rand() % par->height;

		// Random size 1, 2, or 3 pixels
		int size = 1 + (rand() % 8);

		// Random color based on size
		uint16_t color;
		if(size < 3) color = ST77XX_WHITE;
		else if(size < 6) color = ST77XX_YELLOW;
		else color = ST77XX_ORANGE;

		// Draw the star (use your circle function for size >1, pixel for size==1)
		if(size == 1) st7789_draw_pixel(par, x, y, color);
		else st7789_fill_circle_v1(par, x, y, size, color);
	}
}

static void st7789_draw_star5( ST7789_par* par, int cx, int cy, int r_outer, int r_inner, uint16_t color ){
	int x[10];
	int y[10];

	// Start pointing up
	float angle = -M_PI / 2.0f;
	float step  = M_PI / 5.0f; // 36°

	for(int i = 0; i < 10; i++) {
		int r = (i & 1) ? r_inner : r_outer;
		x[i] = cx + (int)(r * cosf(angle));
		y[i] = cy + (int)(r * sinf(angle));
		angle += step;
	}

	// Connect points
	for(int i = 0; i < 10; i++) {
		int j = (i + 1) % 10;
		st7789_draw_line(par, x[i], y[i], x[j], y[j], color);
	}
}

uint8_t step_bits(uint16_t pixel_pos){
	uint8_t val = 0;
	switch(pixel_pos & 7){
		case 7: val = 0; break;
		case 6: val = 1; break;
		case 5: val = 2; break;
		case 4: val = 3; break;
		case 3: val = 4; break;
		case 2: val = 5; break;
		case 1: val = 6; break;
		case 0: val = 7; break;
	}; return val;
}

static void st7789_draw_raw_bitmap_fg(ST7789_par* par, const uint8_t* bitmap, uint16_t x0, uint16_t y0, uint16_t w, uint16_t h, uint16_t fg_color){
	uint16_t total_pixel = w * h;

	uint16_t current_byte_index = 0xFFFF; // invalid initially
	uint8_t byte = 0;

	for (uint16_t pixel = 0; pixel < total_pixel; pixel++) {
		uint16_t x = pixel % w;
		uint16_t y = pixel / w;

		uint16_t byte_index = pixel >> 3;

		// Only read progmem when entering a new byte
		if (byte_index != current_byte_index) {
			current_byte_index = byte_index;
			byte = pgm_read_byte(bitmap + byte_index);
		}

		uint8_t bit = 7 - (pixel & 7);

		if (byte & (1 << bit)) {
			int16_t sx = x0 + x;
			int16_t sy = y0 + y;

			// ignore out-of-bound
			if ((uint16_t)sx >= par->width || (uint16_t)sy >= par->height) continue;

			st7789_draw_pixel(par, sx, sy, fg_color);
		}
	}
}

static void st7789_draw_adjust_bitmap_fg(ST7789_par* par, const uint8_t* bitmap, uint16_t x0, uint16_t y0, uint16_t w, uint16_t h, uint16_t fg_color){
	uint16_t width = _pad_width8(w);
	uint16_t total_pixel = width * h;

	uint16_t current_byte_index = 0xFFFF; // invalid initially
	uint8_t byte = 0;

	for (uint16_t pixel = 0; pixel < total_pixel; pixel++) {
		uint16_t x = pixel % width;
		uint16_t y = pixel / width;

		uint16_t byte_index = pixel >> 3;

		// Only read progmem when entering a new byte
		if (byte_index != current_byte_index){ // oneshot
			current_byte_index = byte_index;
			byte = pgm_read_byte(bitmap + byte_index);
		}

		uint8_t bit = 7 - (pixel & 7);

		if (byte & (1 << bit)) {
			int16_t sx = x0 + x;
			int16_t sy = y0 + y;

			// ignore out-of-bound
			if ((uint16_t)sx >= par->width || (uint16_t)sy >= par->height) continue;

			st7789_draw_pixel(par, sx, sy, fg_color);
		}
	}
}

static void st7789_dump_buffer( ST7789_par* par, const uint16_t* buf, uint16_t bw, uint16_t bh, uint16_t x0, uint16_t y0, uint16_t transparent ){
	if(!buf) return;

	for(uint16_t y = 0; y < bh; y++){
		uint16_t sy = y0 + y;
		if(sy >= par->height) continue;

		for(uint16_t x = 0; x < bw; x++){
			uint16_t sx = x0 + x;
			if(sx >= par->width) continue;

			uint16_t color = buf[y * bw + x];

			if(color == transparent) continue;

			st7789_draw_pixel(par, sx, sy, color);
		}
	}
}

static void st7789_dump_image( ST7789_par* par, uint16_t x0, uint16_t y0, const uint16_t *img, uint16_t w, uint16_t h, uint16_t transparent ){
	for (uint16_t y = 0; y < h; y++) {
		for (uint16_t x = 0; x < w; x++) {

			uint16_t color = pgm_read_word(img + (y * w + x));

			if (color == transparent)
			continue;   // ?? leave background untouched

			st7789_draw_pixel(par, x0 + x, y0 + y, color);
		}
	}
}

// Test pin blink for debugging
static void st7789_test_pin(uint8_t pin) {
	if(pin >= 8) return;
	for(uint8_t repeat = 0; repeat < 10; repeat++) {
		dev()->gpiob->port.var |= (1 << pin);
		_delay_ms(200);
		dev()->gpiob->port.var &= ~(1 << pin);
		_delay_ms(200);
	}
}

/*** Default Setup ***/
static void st7789_setup_gpio(ST7789_par* par){
	// Configure GPIOs as output
	dev()->gpiob->ddr.var |= ((1 << par->cs_pin) |
	(1 << par->dc_pin) |
	(1 << par->rst_pin) |
	(1 << par->sda_pin) |
	(1 << par->scl_pin));

	// Initial states
	dev()->gpiob->port.var |= ((1 << par->cs_pin) | (1 << par->rst_pin) | (1 << ST7789_0_MISO_PIN));
	dev()->gpiob->port.var &= ~(1 << par->dc_pin);
}

static void st7789_setup_spi(void){
	// SPI: Master, MODE0
	dev()->spi->spcr.var = ((1 << SPE) | (1 << MSTR));
	// SPI: Master, MODE3
	//dev()->spi->spcr0.var = ((1 << SPE) | (1 << MSTR) | (1 << CPOL) | (1 << CPHA));
	// SPI: fclk/2
	dev()->spi->spcr.par.spr = 0;
	dev()->spi->spsr.par.spi2x = 1;
	// fclk / 16
	//dev()->spi->spcr0.par.spr = 1;
	//dev()->spi->spsr0.par.spi2x = 0;
	// fclk / 128
	//dev()->spi->spcr0.par.spr = 3;
	//dev()->spi->spsr0.par.spi2x = 0;
}

/*** Initial Screen ***/
static void boot_screen(ST7789_par* par){
	st7789_start(par);
	st7789_set_window(par, 0, 0, 239, 239);
	for (uint32_t i = 0; i < 240UL * 240; i++) {
		st7789_shift_pixel(par, ST77XX_BLACK);
	}
	st7789_stop(par);
}

static ST7789_setup setup_setup = {
	.gpio = st7789_setup_gpio,
	.spi = st7789_setup_spi
};

static ST7789_run run_setup = {
	.init = st7789_init_seq,
	.reset = st7789_reset,
	.start = st7789_start,
	.stop = st7789_stop,
	.draw_pixel = st7789_draw_pixel,
	.fill_pixels = st7789_fill_pixels,
	.fill_screen = st7789_fill_screen,
	.drawfont = st7789_drawfont,
	.drawstring = st7789_drawstring,
	.drawstring_size = st7789_drawstring_size,
	.drawfont8x12 = st7789_drawfont8x12,
	.drawstring8x12 = st7789_drawstring8x12,
	.drawfont16x16 = st7789_drawfont16x16,
	.drawstring12x16 = st7789_drawstring12x16,
	.drawfont24x24 = st7789_drawfont24x24,
	.drawstring16x24 = st7789_drawstring16x24,
	.draw_line = st7789_draw_line,
	.draw_line_eq = st7789_draw_line_eq,
	.draw_circle = st7789_draw_circle,
	.draw_circle_eq = st7789_draw_circle_eq,
	.fill_circle_v1 = st7789_fill_circle_v1,
	.fill_circle_v2 = st7789_fill_circle_v2,
	.draw_random_circles = draw_random_circles,
	.draw_star5 = st7789_draw_star5,
	.draw_raw_bitmap_fg = st7789_draw_raw_bitmap_fg,
	.draw_adjust_bitmap_fg = st7789_draw_adjust_bitmap_fg,
	.dump_buffer = st7789_dump_buffer,
	.dump_image = st7789_dump_image,
	.test_pin = st7789_test_pin
};

/***** Enable ST7789 handler *****/
ST7789 st7789_enable(uint16_t *fb) {
	ST7789 st = {
		.par = {
			.cs_pin = ST7789_0_CS_PIN,
			.dc_pin = ST7789_0_DC_PIN,
			.rst_pin = ST7789_0_RST_PIN,
			.sda_pin = ST7789_0_SDA_PIN,
			.scl_pin = ST7789_0_SCL_PIN,
			.width = 240,
			.height = 240,
			.fb = fb
		},
		.setup = &setup_setup,
		.run = &run_setup
	};

	// Configure GPIOs
	if(st.setup->gpio){st.setup->gpio(&st.par);}

	// Enable SPI
	if(st.setup->spi){st.setup->spi();}
	
	// Hardware reset
	st7789_reset(&st.par);
	
	// Initialization sequence
	st7789_init_seq(&st.par);
	
	// Initial screen
	boot_screen(&st.par);

	return st;
}

/******
C functions have strict lexical scope or act as encapsulated blocks of logic
******/

/*** EOF ***/

