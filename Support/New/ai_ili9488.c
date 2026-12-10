/**********************************************************************
    ILI9488 (320x480 SPI Color TFT Graphics Display Driver)
Author:   <sergio.salazar.santos@gmail.com>
License:  GNU General Public License
Hardware: Atmega324A (SPI Mode 0)
Date:     10/12/2026
**********************************************************************/
/*** Library ***/
#include "ili9488.h"

/*** Compact 5x7 ASCII Font (0x20 ' ' .. 0x7E '~', 95 chars x 5 bytes = 475 bytes in Flash) ***/
static const uint8_t FONT5X7[95][5] PROGMEM = {
    {0x00,0x00,0x00,0x00,0x00}, {0x00,0x00,0x5F,0x00,0x00}, {0x00,0x07,0x00,0x07,0x00}, // ' ', '!', '"'
    {0x14,0x7F,0x14,0x7F,0x14}, {0x24,0x2A,0x7F,0x2A,0x12}, {0x23,0x13,0x08,0x64,0x62}, // '#', '$', '%'
    {0x36,0x49,0x55,0x22,0x50}, {0x00,0x05,0x03,0x00,0x00}, {0x00,0x1C,0x22,0x41,0x00}, // '&', ''', '('
    {0x00,0x41,0x22,0x1C,0x00}, {0x14,0x08,0x3E,0x08,0x14}, {0x08,0x08,0x3E,0x08,0x08}, // ')', '*', '+'
    {0x00,0x50,0x30,0x00,0x00}, {0x08,0x08,0x08,0x08,0x08}, {0x00,0x60,0x60,0x00,0x00}, // ',', '-', '.'
    {0x20,0x10,0x08,0x04,0x02}, {0x3E,0x51,0x49,0x45,0x3E}, {0x00,0x42,0x7F,0x40,0x00}, // '/', '0', '1'
    {0x42,0x61,0x51,0x49,0x46}, {0x21,0x41,0x45,0x4B,0x31}, {0x18,0x14,0x12,0x7F,0x10}, // '2', '3', '4'
    {0x27,0x45,0x45,0x45,0x39}, {0x3C,0x4A,0x49,0x49,0x30}, {0x01,0x71,0x09,0x05,0x03}, // '5', '6', '7'
    {0x36,0x49,0x49,0x49,0x36}, {0x06,0x49,0x49,0x29,0x1E}, {0x00,0x36,0x36,0x00,0x00}, // '8', '9', ':'
    {0x00,0x56,0x36,0x00,0x00}, {0x08,0x14,0x22,0x41,0x00}, {0x14,0x14,0x14,0x14,0x14}, // ';', '<', '='
    {0x00,0x41,0x22,0x14,0x08}, {0x02,0x01,0x51,0x09,0x06}, {0x32,0x49,0x79,0x41,0x3E}, // '>', '?', '@'
    {0x7E,0x11,0x11,0x11,0x7E}, {0x7F,0x49,0x49,0x49,0x36}, {0x3E,0x41,0x41,0x41,0x22}, // 'A', 'B', 'C'
    {0x7F,0x41,0x41,0x22,0x1C}, {0x7F,0x49,0x49,0x49,0x41}, {0x7F,0x09,0x09,0x09,0x01}, // 'D', 'E', 'F'
    {0x3E,0x41,0x49,0x49,0x7A}, {0x7F,0x08,0x08,0x08,0x7F}, {0x00,0x41,0x7F,0x41,0x00}, // 'G', 'H', 'I'
    {0x20,0x40,0x41,0x3F,0x01}, {0x7F,0x08,0x14,0x22,0x41}, {0x7F,0x40,0x40,0x40,0x40}, // 'J', 'K', 'L'
    {0x7F,0x02,0x0C,0x02,0x7F}, {0x7F,0x04,0x08,0x10,0x7F}, {0x3E,0x41,0x41,0x41,0x3E}, // 'M', 'N', 'O'
    {0x7F,0x09,0x09,0x09,0x06}, {0x3E,0x41,0x51,0x21,0x5E}, {0x7F,0x09,0x19,0x29,0x46}, // 'P', 'Q', 'R'
    {0x46,0x49,0x49,0x49,0x31}, {0x01,0x01,0x7F,0x01,0x01}, {0x3F,0x40,0x40,0x40,0x3F}, // 'S', 'T', 'U'
    {0x1F,0x20,0x40,0x20,0x1F}, {0x3F,0x40,0x38,0x40,0x3F}, {0x63,0x14,0x08,0x14,0x63}, // 'V', 'W', 'X'
    {0x07,0x08,0x70,0x08,0x07}, {0x61,0x51,0x49,0x45,0x43}, {0x00,0x7F,0x41,0x41,0x00}, // 'Y', 'Z', '['
    {0x02,0x04,0x08,0x10,0x20}, {0x00,0x41,0x41,0x7F,0x00}, {0x04,0x02,0x01,0x02,0x04}, // '\', ']', '^'
    {0x40,0x40,0x40,0x40,0x40}, {0x00,0x01,0x02,0x04,0x00}, {0x20,0x54,0x54,0x54,0x78}, // '_', '`', 'a'
    {0x7F,0x48,0x44,0x44,0x38}, {0x38,0x44,0x44,0x44,0x20}, {0x38,0x44,0x44,0x48,0x7F}, // 'b', 'c', 'd'
    {0x38,0x54,0x54,0x54,0x18}, {0x08,0x7E,0x09,0x01,0x02}, {0x0C,0x52,0x52,0x52,0x3E}, // 'e', 'f', 'g'
    {0x7F,0x08,0x04,0x04,0x78}, {0x00,0x44,0x7D,0x40,0x00}, {0x20,0x40,0x44,0x3D,0x00}, // 'h', 'i', 'j'
    {0x7F,0x10,0x28,0x44,0x00}, {0x00,0x41,0x7F,0x40,0x00}, {0x7C,0x04,0x18,0x04,0x78}, // 'k', 'l', 'm'
    {0x7C,0x08,0x04,0x04,0x78}, {0x38,0x44,0x44,0x44,0x38}, {0x7C,0x14,0x14,0x14,0x08}, // 'n', 'o', 'p'
    {0x08,0x14,0x14,0x18,0x7C}, {0x7C,0x08,0x04,0x04,0x08}, {0x48,0x54,0x54,0x54,0x20}, // 'q', 'r', 's'
    {0x04,0x3F,0x44,0x40,0x20}, {0x3C,0x40,0x40,0x20,0x7C}, {0x1C,0x20,0x40,0x20,0x1C}, // 't', 'u', 'v'
    {0x3C,0x40,0x30,0x40,0x3C}, {0x44,0x28,0x10,0x28,0x44}, {0x0C,0x50,0x50,0x50,0x3C}, // 'w', 'x', 'y'
    {0x44,0x64,0x54,0x4C,0x44}, {0x00,0x08,0x36,0x41,0x00}, {0x00,0x00,0x7F,0x00,0x00}, // 'z', '{', '|'
    {0x00,0x41,0x36,0x08,0x00}, {0x08,0x04,0x08,0x10,0x08}                              // '}', '~'
};

/*** Procedure & Function Declaration ***/
static void ILI9488_set_rotation(ili9488_par* par, uint8_t rotation);
static void ILI9488_backlight(ili9488_par* par, uint8_t on);
static void ILI9488_set_window(ili9488_par* par, uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1);
static void ILI9488_fill_screen(ili9488_par* par, uint16_t rgb565);
static void ILI9488_draw_pixel(ili9488_par* par, uint16_t x, uint16_t y, uint16_t rgb565);
static void ILI9488_draw_hline(ili9488_par* par, uint16_t x, uint16_t y, uint16_t w, uint16_t rgb565);
static void ILI9488_draw_vline(ili9488_par* par, uint16_t x, uint16_t y, uint16_t h, uint16_t rgb565);
static void ILI9488_fill_rect(ili9488_par* par, uint16_t x, uint16_t y, uint16_t w, uint16_t h, uint16_t rgb565);
static void ILI9488_draw_rect(ili9488_par* par, uint16_t x, uint16_t y, uint16_t w, uint16_t h, uint16_t rgb565);
static void ILI9488_draw_line(ili9488_par* par, int16_t x0, int16_t y0, int16_t x1, int16_t y1, uint16_t rgb565);
static void ILI9488_draw_circle(ili9488_par* par, int16_t xc, int16_t yc, int16_t r, uint16_t rgb565);
static void ILI9488_draw_char(ili9488_par* par, uint16_t x, uint16_t y, char c, uint16_t fg, uint16_t bg, uint8_t scale);
static void ILI9488_draw_str(ili9488_par* par, uint16_t x, uint16_t y, const char* s, uint16_t fg, uint16_t bg, uint8_t scale);
static void ILI9488_draw_int(ili9488_par* par, uint16_t x, uint16_t y, int32_t num, uint16_t fg, uint16_t bg, uint8_t scale);
static void ILI9488_draw_float(ili9488_par* par, uint16_t x, uint16_t y, float num, uint8_t decimals, uint16_t fg, uint16_t bg, uint8_t scale);

/*** Shared V-Table ***/
static ili9488_run run_setup = {
    .set_rotation = ILI9488_set_rotation,
    .backlight    = ILI9488_backlight,
    .set_window   = ILI9488_set_window,
    .fill_screen  = ILI9488_fill_screen,
    .draw_pixel   = ILI9488_draw_pixel,
    .draw_hline   = ILI9488_draw_hline,
    .draw_vline   = ILI9488_draw_vline,
    .fill_rect    = ILI9488_fill_rect,
    .draw_rect    = ILI9488_draw_rect,
    .draw_line    = ILI9488_draw_line,
    .draw_circle  = ILI9488_draw_circle,
    .draw_char    = ILI9488_draw_char,
    .draw_str     = ILI9488_draw_str,
    .draw_int     = ILI9488_draw_int,
    .draw_float   = ILI9488_draw_float
};

/*** Fast Hardware SPI Inline Helpers ***/
static inline void SPI_fast_tx(uint8_t byte)
{
    dev()->spi->spdr.var = byte;
    while(!(dev()->spi->spsr.var & (1U << SPIF)));
}

static void ILI9488_write_cmd(ili9488_par* par, uint8_t cmd)
{
    par->ctrl_gpio->port.var &= ~(par->dc_mask | par->cs_mask); // DC=0, CS=0
    SPI_fast_tx(cmd);
    par->ctrl_gpio->port.var |= par->cs_mask;
}

static void ILI9488_write_data(ili9488_par* par, uint8_t data)
{
    par->ctrl_gpio->port.var |=  par->dc_mask; // DC=1
    par->ctrl_gpio->port.var &= ~par->cs_mask; // CS=0
    SPI_fast_tx(data);
    par->ctrl_gpio->port.var |= par->cs_mask;
}

static inline void ILI9488_rgb565_to_666(uint16_t rgb565, uint8_t* r6, uint8_t* g6, uint8_t* b6)
{
    *r6 = (uint8_t)((rgb565 >> 8) & 0xF8U);
    *g6 = (uint8_t)((rgb565 >> 3) & 0xFCU);
    *b6 = (uint8_t)((rgb565 << 3) & 0xF8U);
}

/*** Constructor ***/
ILI9488_Handle ili9488_enable(
    Atmega324A_GpioRegister* ctrl_gpio,
    uint8_t cs_bit,
    uint8_t dc_bit,
    uint8_t rst_bit,
    uint8_t bl_bit,
    uint8_t rotation
)
{
    uint8_t cs_m  = (uint8_t)(1U << (cs_bit & 0x07));
    uint8_t dc_m  = (uint8_t)(1U << (dc_bit & 0x07));
    uint8_t rst_m = (rst_bit < 8U) ? (uint8_t)(1U << rst_bit) : 0U;
    uint8_t bl_m  = (bl_bit  < 8U) ? (uint8_t)(1U << bl_bit)  : 0U;

    ctrl_gpio->ddr.var  |= (cs_m | dc_m | rst_m | bl_m);
    ctrl_gpio->port.var |= (cs_m | dc_m | rst_m | bl_m);

    ILI9488_Handle setup = {
        .par = {
            .spi       = spi(),
            .ctrl_gpio = ctrl_gpio,
            .cs_mask   = cs_m,
            .dc_mask   = dc_m,
            .rst_mask  = rst_m,
            .bl_mask   = bl_m,
            .rotation  = rotation,
            .width     = ILI9488_NATIVE_WIDTH,
            .height    = ILI9488_NATIVE_HEIGHT
        },
        .run = &run_setup
    };

    setup.par.spi->mode(SPI_MODE0);

    // Hardware Reset Pulse (if RST pin wired)
    if(rst_m){
        ctrl_gpio->port.var &= ~rst_m;
        _delay_ms(20);
        ctrl_gpio->port.var |= rst_m;
        _delay_ms(120);
    }

    ILI9488_write_cmd(&setup.par, ILI9488_CMD_SWRESET);
    _delay_ms(120);

    // Power & VCOM Control
    ILI9488_write_cmd(&setup.par, ILI9488_CMD_PWCTR1);
    ILI9488_write_data(&setup.par, 0x17U);
    ILI9488_write_data(&setup.par, 0x15U);

    ILI9488_write_cmd(&setup.par, ILI9488_CMD_PWCTR2);
    ILI9488_write_data(&setup.par, 0x41U);

    ILI9488_write_cmd(&setup.par, ILI9488_CMD_VMCTR1);
    ILI9488_write_data(&setup.par, 0x00U);
    ILI9488_write_data(&setup.par, 0x12U);
    ILI9488_write_data(&setup.par, 0x80U);

    // SPI Interface Mode & 18-bit RGB666 Pixel Format (0x66)
    ILI9488_write_cmd(&setup.par, ILI9488_CMD_IFMODE);
    ILI9488_write_data(&setup.par, 0x00U);

    ILI9488_write_cmd(&setup.par, ILI9488_CMD_COLMOD);
    ILI9488_write_data(&setup.par, 0x66U);

    ILI9488_write_cmd(&setup.par, ILI9488_CMD_FRMCTR1);
    ILI9488_write_data(&setup.par, 0xA0U);

    ILI9488_write_cmd(&setup.par, ILI9488_CMD_INVCTR);
    ILI9488_write_data(&setup.par, 0x02U);

    ILI9488_write_cmd(&setup.par, ILI9488_CMD_DFUNCTR);
    ILI9488_write_data(&setup.par, 0x02U);
    ILI9488_write_data(&setup.par, 0x02U);

    ILI9488_write_cmd(&setup.par, ILI9488_CMD_SLPOUT);
    _delay_ms(120);

    ILI9488_write_cmd(&setup.par, ILI9488_CMD_DISPON);
    _delay_ms(20);

    ILI9488_set_rotation(&setup.par, rotation);
    ILI9488_fill_screen(&setup.par, ILI9488_BLACK);

    return setup;
}

/*** Procedure & Function Definition ***/
static void ILI9488_set_rotation(ili9488_par* par, uint8_t rotation)
{
    par->rotation = (rotation & 0x03U);
    uint8_t madctl;

    switch(par->rotation){
        case ILI9488_LANDSCAPE:
            madctl      = 0x28U; // MV | BGR
            par->width  = ILI9488_NATIVE_HEIGHT;
par->height = ILI9488_NATIVE_WIDTH;
break;
case ILI9488_PORTRAIT_INV:
madctl      = 0x88U; // MY | BGR
par->width  = ILI9488_NATIVE_WIDTH;
par->height = ILI9488_NATIVE_HEIGHT;
break;
case ILI9488_LANDSCAPE_INV:
madctl      = 0xE8U; // MY | MX | MV | BGR
par->width  = ILI9488_NATIVE_HEIGHT;
par->height = ILI9488_NATIVE_WIDTH;
break;
case ILI9488_PORTRAIT:
default:
madctl      = 0x48U; // MX | BGR
par->width  = ILI9488_NATIVE_WIDTH;
par->height = ILI9488_NATIVE_HEIGHT;
break;
}
ILI9488_write_cmd(par, ILI9488_CMD_MADCTL);
ILI9488_write_data(par, madctl);
}
static void ILI9488_backlight(ili9488_par* par, uint8_t on)
{
if(!par->bl_mask) return;
if(on) par->ctrl_gpio->port.var |=  par->bl_mask;
else   par->ctrl_gpio->port.var &= ~par->bl_mask;
}
static void ILI9488_set_window(ili9488_par* par, uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1)
{
// CASET (0x2A)
par->ctrl_gpio->port.var &= ~(par->dc_mask | par->cs_mask);
SPI_fast_tx(ILI9488_CMD_CASET);
par->ctrl_gpio->port.var |= par->dc_mask;
SPI_fast_tx((uint8_t)(x0 >> 8));
SPI_fast_tx((uint8_t)(x0 & 0xFFU));
SPI_fast_tx((uint8_t)(x1 >> 8));
SPI_fast_tx((uint8_t)(x1 & 0xFFU));
// PASET (0x2B)
par->ctrl_gpio->port.var &= ~par->dc_mask;
SPI_fast_tx(ILI9488_CMD_PASET);
par->ctrl_gpio->port.var |= par->dc_mask;
SPI_fast_tx((uint8_t)(y0 >> 8));
SPI_fast_tx((uint8_t)(y0 & 0xFFU));
SPI_fast_tx((uint8_t)(y1 >> 8));
SPI_fast_tx((uint8_t)(y1 & 0xFFU));
// RAMWR (0x2C) - leaves CS LOW and DC HIGH ready for pixel stream!
par->ctrl_gpio->port.var &= ~par->dc_mask;
SPI_fast_tx(ILI9488_CMD_RAMWR);
par->ctrl_gpio->port.var |= par->dc_mask;
}
static void ILI9488_fill_rect(ili9488_par* par, uint16_t x, uint16_t y, uint16_t w, uint16_t h, uint16_t rgb565)
{
if(x >= par->width || y >= par->height || w == 0U || h == 0U) return;
if((x + w) > par->width)  w = (uint16_t)(par->width  - x);
if((y + h) > par->height) h = (uint16_t)(par->height - y);
uint8_t r6, g6, b6;
ILI9488_rgb565_to_666(rgb565, &r6, &g6, &b6);
uint32_t total_pixels = (uint32_t)w * (uint32_t)h;
ILI9488_set_window(par, x, y, (uint16_t)(x + w - 1U), (uint16_t)(y + h - 1U));
while(total_pixels--){
SPI_fast_tx(r6);
SPI_fast_tx(g6);
SPI_fast_tx(b6);
}
par->ctrl_gpio->port.var |= par->cs_mask;
}
static void ILI9488_fill_screen(ili9488_par* par, uint16_t rgb565)
{
ILI9488_fill_rect(par, 0U, 0U, par->width, par->height, rgb565);
}
static void ILI9488_draw_pixel(ili9488_par* par, uint16_t x, uint16_t y, uint16_t rgb565)
{
if(x >= par->width || y >= par->height) return;
uint8_t r6, g6, b6;
ILI9488_rgb565_to_666(rgb565, &r6, &g6, &b6);
ILI9488_set_window(par, x, y, x, y);
SPI_fast_tx(r6);
SPI_fast_tx(g6);
SPI_fast_tx(b6);
par->ctrl_gpio->port.var |= par->cs_mask;
}
static void ILI9488_draw_hline(ili9488_par* par, uint16_t x, uint16_t y, uint16_t w, uint16_t rgb565)
{
ILI9488_fill_rect(par, x, y, w, 1U, rgb565);
}
static void ILI9488_draw_vline(ili9488_par* par, uint16_t x, uint16_t y, uint16_t h, uint16_t rgb565)
{
ILI9488_fill_rect(par, x, y, 1U, h, rgb565);
}
static void ILI9488_draw_rect(ili9488_par* par, uint16_t x, uint16_t y, uint16_t w, uint16_t h, uint16_t rgb565)
{
if(w == 0U || h == 0U) return;
ILI9488_draw_hline(par, x, y, w, rgb565);
ILI9488_draw_hline(par, x, (uint16_t)(y + h - 1U), w, rgb565);
ILI9488_draw_vline(par, x, y, h, rgb565);
ILI9488_draw_vline(par, (uint16_t)(x + w - 1U), y, h, rgb565);
}
static void ILI9488_draw_line(ili9488_par* par, int16_t x0, int16_t y0, int16_t x1, int16_t y1, uint16_t rgb565)
{
int16_t dx  = (x1 > x0) ? (x1 - x0) : (x0 - x1);
int16_t sx  = (x0 < x1) ? 1 : -1;
int16_t dy  = (y1 > y0) ? (y0 - y1) : (y1 - y0);
int16_t sy  = (y0 < y1) ? 1 : -1;
int16_t err = dx + dy;
while(1){
if(x0 >= 0 && y0 >= 0){
ILI9488_draw_pixel(par, (uint16_t)x0, (uint16_t)y0, rgb565);
}
if(x0 == x1 && y0 == y1) break;
int16_t e2 = 2 * err;
if(e2 >= dy){ err += dy; x0 += sx; }
if(e2 <= dx){ err += dx; y0 += sy; }
}
}
static void ILI9488_draw_circle(ili9488_par* par, int16_t xc, int16_t yc, int16_t r, uint16_t rgb565)
{
int16_t x = 0, y = r;
int16_t d = 3 - (2 * r);
while(y >= x){
ILI9488_draw_pixel(par, (uint16_t)(xc + x), (uint16_t)(yc + y), rgb565);
ILI9488_draw_pixel(par, (uint16_t)(xc - x), (uint16_t)(yc + y), rgb565);
ILI9488_draw_pixel(par, (uint16_t)(xc + x), (uint16_t)(yc - y), rgb565);
ILI9488_draw_pixel(par, (uint16_t)(xc - x), (uint16_t)(yc - y), rgb565);
ILI9488_draw_pixel(par, (uint16_t)(xc + y), (uint16_t)(yc + x), rgb565);
ILI9488_draw_pixel(par, (uint16_t)(xc - y), (uint16_t)(yc + x), rgb565);
ILI9488_draw_pixel(par, (uint16_t)(xc + y), (uint16_t)(yc - x), rgb565);
ILI9488_draw_pixel(par, (uint16_t)(xc - y), (uint16_t)(yc - x), rgb565);
x++;
if(d > 0){ y--; d += 4 * (x - y) + 10; }
else     { d += 4 * x + 6; }
}
}
static void ILI9488_draw_char(ili9488_par* par, uint16_t x, uint16_t y, char c, uint16_t fg, uint16_t bg, uint8_t scale)
{
if(scale == 0U) scale = 1U;
if(c < 0x20 || c > 0x7E) c = '?';
uint8_t idx = (uint8_t)(c - 0x20);
uint8_t fg_r, fg_g, fg_b, bg_r, bg_g, bg_b;
ILI9488_rgb565_to_666(fg, &fg_r, &fg_g, &fg_b);
ILI9488_rgb565_to_666(bg, &bg_r, &bg_g, &bg_b);
uint16_t char_w = (uint16_t)(6U * scale);
uint16_t char_h = (uint16_t)(8U * scale);
if((x + char_w) > par->width || (y + char_h) > par->height) return;
ILI9488_set_window(par, x, y, (uint16_t)(x + char_w - 1U), (uint16_t)(y + char_h - 1U));
for(uint8_t row = 0U; row < 8U; row++){
for(uint8_t sy = 0U; sy < scale; sy++){
for(uint8_t col = 0U; col < 6U; col++){
uint8_t bits = (col < 5U) ? pgm_read_byte(&FONT5X7[idx][col]) : 0x00U;
uint8_t on   = (row < 7U && (bits & (uint8_t)(1U << row))) ? 1U : 0U;
for(uint8_t sx = 0U; sx < scale; sx++){
if(on){
SPI_fast_tx(fg_r);
SPI_fast_tx(fg_g);
SPI_fast_tx(fg_b);
} else {
SPI_fast_tx(bg_r);
SPI_fast_tx(bg_g);
SPI_fast_tx(bg_b);
}
}
}
}
}
par->ctrl_gpio->port.var |= par->cs_mask;
}
static void ILI9488_draw_str(ili9488_par* par, uint16_t x, uint16_t y, const char* s, uint16_t fg, uint16_t bg, uint8_t scale)
{
if(!s) return;
if(scale == 0U) scale = 1U;
uint16_t step_x = (uint16_t)(6U * scale);
uint16_t step_y = (uint16_t)(8U * scale);
uint16_t cx = x;
while(*s){
if(*s == '\n'){
cx = x;
y += step_y;
} else {
if((cx + step_x) > par->width){
cx = x;
y += step_y;
}
ILI9488_draw_char(par, cx, y, *s, fg, bg, scale);
cx += step_x;
}
s++;
}
}
static void ILI9488_draw_int(ili9488_par* par, uint16_t x, uint16_t y, int32_t num, uint16_t fg, uint16_t bg, uint8_t scale)
{
char buf[13];
uint8_t i = 0U;
uint32_t val;
if(scale == 0U) scale = 1U;
uint16_t step_x = (uint16_t)(6U * scale);
if(num < 0L){
ILI9488_draw_char(par, x, y, '-', fg, bg, scale);
x += step_x;
val = (uint32_t)(-(num + 1L)) + 1UL;
} else {
val = (uint32_t)num;
}
if(val == 0UL){
ILI9488_draw_char(par, x, y, '0', fg, bg, scale);
return;
}
while(val > 0UL && i < sizeof(buf)){
buf[i++] = (char)('0' + (val % 10UL));
val /= 10UL;
}
while(i > 0U){
ILI9488_draw_char(par, x, y, buf[--i], fg, bg, scale);
x += step_x;
}
}
static void ILI9488_draw_float(ili9488_par* par, uint16_t x, uint16_t y, float num, uint8_t decimals, uint16_t fg, uint16_t bg, uint8_t scale)
{
if(scale == 0U) scale = 1U;
uint16_t step_x = (uint16_t)(6U * scale);
if(num < 0.0f){
ILI9488_draw_char(par, x, y, '-', fg, bg, scale);
x += step_x;
num = -num;
}
int32_t int_part = (int32_t)num;
ILI9488_draw_int(par, x, y, int_part, fg, bg, scale);
// Advance x past integer digits
int32_t tmp = int_part;
do { x += step_x; tmp /= 10L; } while(tmp > 0L);
if(decimals > 0U){
ILI9488_draw_char(par, x, y, '.', fg, bg, scale);
x += step_x;
float frac = num - (float)int_part;
for(uint8_t d = 0U; d < decimals; d++){
frac *= 10.0f;
uint8_t digit = (uint8_t)frac;
ILI9488_draw_char(par, x, y, (char)('0' + (digit % 10U)), fg, bg, scale);
x += step_x;
frac -= (float)digit;
}
}
}
/*** EOF ***/

