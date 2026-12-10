/**********************************************************************
    MAX7219 (Cascaded 8x8 LED Matrix & 8-Digit 7-Segment SPI Driver)
Author:   <sergio.salazar.santos@gmail.com>
License:  GNU General Public License
Hardware: Atmega324A (SPI Mode 0)
Date:     10/12/2026
**********************************************************************/
/*** Library ***/
#include "max7219.h"

/*** Procedure & Function Declaration ***/
static void MAX7219_write_all(max7219_par* par, uint8_t reg, uint8_t data);
static void MAX7219_write_chip(max7219_par* par, uint8_t chip, uint8_t reg, uint8_t data);
static void MAX7219_set_intensity(max7219_par* par, uint8_t level);
static void MAX7219_set_decode_mode(max7219_par* par, uint8_t mode);
static void MAX7219_shutdown(max7219_par* par, uint8_t sleep);
static void MAX7219_display_test(max7219_par* par, uint8_t enable);
static void MAX7219_clear(max7219_par* par);
static void MAX7219_flush(max7219_par* par);
static void MAX7219_set_pixel(max7219_par* par, uint8_t x, uint8_t y, uint8_t on);
static void MAX7219_set_row(max7219_par* par, uint8_t chip, uint8_t row, uint8_t bits);
static void MAX7219_write_matrix(max7219_par* par, uint8_t chip, const uint8_t rows[8]);
static void MAX7219_set_digit(max7219_par* par, uint8_t chip, uint8_t digit, uint8_t val, uint8_t dp);
static void MAX7219_print_int(max7219_par* par, uint8_t chip, int32_t num);

/*** Shared V-Table ***/
static max7219_run run_setup = {
    .write_all       = MAX7219_write_all,
    .write_chip      = MAX7219_write_chip,
    .set_intensity   = MAX7219_set_intensity,
    .set_decode_mode = MAX7219_set_decode_mode,
    .shutdown        = MAX7219_shutdown,
    .display_test    = MAX7219_display_test,
    .clear           = MAX7219_clear,
    .flush           = MAX7219_flush,
    .set_pixel       = MAX7219_set_pixel,
    .set_row         = MAX7219_set_row,
    .write_matrix    = MAX7219_write_matrix,
    .set_digit       = MAX7219_set_digit,
    .print_int       = MAX7219_print_int
};

/*** Internal SPI Chip-Select Helpers ***/
static inline void MAX7219_cs_low(max7219_par* par)
{
    par->spi->mode(SPI_MODE0);
    par->cs_gpio->port.var &= ~par->cs_mask;
}

static inline void MAX7219_cs_high(max7219_par* par)
{
    par->cs_gpio->port.var |= par->cs_mask;
}

/*** Constructor ***/
MAX7219_Handle max7219_enable(
    Atmega324A_GpioRegister* cs_gpio,
    uint8_t cs_bit,
    uint8_t num_chips,
    uint8_t decode_mode,
    uint8_t intensity
)
{
    uint8_t mask  = (uint8_t)(1U << (cs_bit & 0x07));
    uint8_t chips = (num_chips >= 1U && num_chips <= MAX7219_MAX_CHIPS) ? num_chips : 1U;

    cs_gpio->ddr.var  |= mask;
    cs_gpio->port.var |= mask; // LOAD / CS idle HIGH

    MAX7219_Handle setup = {
        .par = {
            .spi         = spi(),
            .cs_gpio     = cs_gpio,
            .cs_mask     = mask,
            .num_chips   = chips,
            .decode_mode = decode_mode,
            .intensity   = (intensity & 0x0FU),
            .fb          = {{0}}
        },
        .run = &run_setup
    };

    MAX7219_display_test(&setup.par, 0U);
    MAX7219_write_all(&setup.par, MAX7219_REG_SCAN_LIMIT, 0x07U); // Enable all 8 digits/rows
    MAX7219_set_decode_mode(&setup.par, decode_mode);
    MAX7219_set_intensity(&setup.par, intensity);
    MAX7219_clear(&setup.par);
    MAX7219_shutdown(&setup.par, 0U); // Wake up into normal operation

    return setup;
}

/*** Procedure & Function Definition ***/
static void MAX7219_write_all(max7219_par* par, uint8_t reg, uint8_t data)
{
    MAX7219_cs_low(par);
    for(uint8_t c = 0U; c < par->num_chips; c++){
        par->spi->write(reg);
        par->spi->write(data);
    }
    MAX7219_cs_high(par);
}

static void MAX7219_write_chip(max7219_par* par, uint8_t chip, uint8_t reg, uint8_t data)
{
    if(chip >= par->num_chips) return;

    MAX7219_cs_low(par);
    // Shift furthest chip (num_chips - 1) first; send NO-OP (0x00, 0x00) to non-target chips
    for(int8_t c = (int8_t)(par->num_chips - 1U); c >= 0; c--){
        if((uint8_t)c == chip){
            par->spi->write(reg);
            par->spi->write(data);
        } else {
            par->spi->write(MAX7219_REG_NOOP);
            par->spi->write(0x00U);
        }
    }
    MAX7219_cs_high(par);
}

static void MAX7219_set_intensity(max7219_par* par, uint8_t level)
{
    par->intensity = (level & 0x0FU);
    MAX7219_write_all(par, MAX7219_REG_INTENSITY, par->intensity);
}

static void MAX7219_set_decode_mode(max7219_par* par, uint8_t mode)
{
    par->decode_mode = mode;
    MAX7219_write_all(par, MAX7219_REG_DECODE_MODE, par->decode_mode);
}

static void MAX7219_shutdown(max7219_par* par, uint8_t sleep)
{
    MAX7219_write_all(par, MAX7219_REG_SHUTDOWN, sleep ? 0x00U : 0x01U);
}

static void MAX7219_display_test(max7219_par* par, uint8_t enable)
{
    MAX7219_write_all(par, MAX7219_REG_DISP_TEST, enable ? 0x01U : 0x00U);
}

static void MAX7219_flush(max7219_par* par)
{
    for(uint8_t row = 0U; row < 8U; row++){
        MAX7219_cs_low(par);
        for(int8_t c = (int8_t)(par->num_chips - 1U); c >= 0; c--){
            par->spi->write((uint8_t)(MAX7219_REG_DIGIT0 + row));
            par->spi->write(par->fb[c][row]);
        }
        MAX7219_cs_high(par);
    }
}

static void MAX7219_clear(max7219_par* par)
{
    uint8_t blank = (par->decode_mode == MAX7219_DECODE_ALL_BCD) ? MAX7219_CHAR_BLANK : 0x00U;
    for(uint8_t c = 0U; c < par->num_chips; c++){
        for(uint8_t r = 0U; r < 8U; r++){
            par->fb[c][r] = blank;
        }
    }
    MAX7219_flush(par);
}

static void MAX7219_set_pixel(max7219_par* par, uint8_t x, uint8_t y, uint8_t on)
{
    uint8_t chip = x >> 3;
    uint8_t col  = x & 0x07U;
    if(chip >= par->num_chips || y >= 8U) return;

    uint8_t bit_mask = (uint8_t)(0x80U >> col);
    if(on) par->fb[chip][y] |=  bit_mask;
    else   par->fb[chip][y] &= ~bit_mask;
}

static void MAX7219_set_row(max7219_par* par, uint8_t chip, uint8_t row, uint8_t bits)
{
    if(chip < par->num_chips && row < 8U){
        par->fb[chip][row] = bits;
        MAX7219_write_chip(par, chip, (uint8_t)(MAX7219_REG_DIGIT0 + row), bits);
    }
}

static void MAX7219_write_matrix(max7219_par* par, uint8_t chip, const uint8_t rows[8])
{
    if(chip >= par->num_chips || !rows) return;
    for(uint8_t r = 0U; r < 8U; r++){
        par->fb[chip][r] = rows[r];
        MAX7219_write_chip(par, chip, (uint8_t)(MAX7219_REG_DIGIT0 + r), rows[r]);
    }
}

static void MAX7219_set_digit(max7219_par* par, uint8_t chip, uint8_t digit, uint8_t val, uint8_t dp)
{
    if(chip < par->num_chips && digit < 8U){
        uint8_t encoded = (uint8_t)((val & 0x0FU) | (dp ? MAX7219_DP_FLAG : 0x00U));
        par->fb[chip][digit] = encoded;
        MAX7219_write_chip(par, chip, (uint8_t)(MAX7219_REG_DIGIT0 + digit), encoded);
    }
}

static void MAX7219_print_int(max7219_par* par, uint8_t chip, int32_t num)
{
    if(chip >= par->num_chips) return;

    uint8_t neg = 0U;
    uint32_t val;

    if(num < 0L){
        neg = 1U;
        val = (uint32_t)(-(num + 1L)) + 1UL;
    } else {
        val = (uint32_t)num;
    }

    for(uint8_t d = 0U; d < 8U; d++){
        uint8_t code;
        if(d == 0U){
            code = (uint8_t)(val % 10UL);
            val /= 10UL;
        } else if(val > 0UL){
            code = (uint8_t)(val % 10UL);
            val /= 10UL;
        } else if(neg){
            code = MAX7219_CHAR_MINUS;
            neg = 0U;
        } else {
            code = MAX7219_CHAR_BLANK;
        }
        MAX7219_set_digit(par, chip, d, code, 0U);
    }
}

/*** EOF ***/

