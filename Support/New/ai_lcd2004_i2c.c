/**********************************************************************
    LCD2004_I2C (HD44780 20x4 / 16x2 via PCF8574 I2C Backpack)
Author:   <sergio.salazar.santos@gmail.com>
License:  GNU General Public License
Hardware: Atmega324A + PCF8574 Backpack (0x27 / 0x3F)
Date:     10/12/2026
**********************************************************************/
/*** Library ***/
#include "lcd2004_i2c.h"

/*** DDRAM Row Offsets for 20x4 & 16x2 ***/
static const uint8_t LCD_ROW_OFFSET[4] = { 0x00U, 0x40U, 0x14U, 0x54U };

/*** Procedure & Function Declaration ***/
static void LCD_I2C_command(lcd2004_i2c_par* par, uint8_t cmd);
static void LCD_I2C_clear(lcd2004_i2c_par* par);
static void LCD_I2C_home(lcd2004_i2c_par* par);
static void LCD_I2C_gotoxy(lcd2004_i2c_par* par, uint8_t row, uint8_t col);
static void LCD_I2C_putch(lcd2004_i2c_par* par, char c);
static void LCD_I2C_puts(lcd2004_i2c_par* par, const char* s);
static void LCD_I2C_puts_at(lcd2004_i2c_par* par, uint8_t row, uint8_t col, const char* s);
static void LCD_I2C_string_size(lcd2004_i2c_par* par, const char* s, uint8_t size);
static void LCD_I2C_put_int(lcd2004_i2c_par* par, int32_t num);
static void LCD_I2C_put_float(lcd2004_i2c_par* par, float num, uint8_t decimals);
static void LCD_I2C_backlight(lcd2004_i2c_par* par, uint8_t on);
static void LCD_I2C_display(lcd2004_i2c_par* par, uint8_t on);
static void LCD_I2C_cursor(lcd2004_i2c_par* par, uint8_t on);
static void LCD_I2C_blink(lcd2004_i2c_par* par, uint8_t on);
static void LCD_I2C_create_char(lcd2004_i2c_par* par, uint8_t slot, const uint8_t charmap[8]);

/*** Shared V-Table ***/
static lcd2004_i2c_run run_setup = {
    .command     = LCD_I2C_command,
    .clear       = LCD_I2C_clear,
    .home        = LCD_I2C_home,
    .gotoxy      = LCD_I2C_gotoxy,
    .putch       = LCD_I2C_putch,
    .puts        = LCD_I2C_puts,
    .puts_at     = LCD_I2C_puts_at,
    .string_size = LCD_I2C_string_size,
    .put_int     = LCD_I2C_put_int,
    .put_float   = LCD_I2C_put_float,
    .backlight   = LCD_I2C_backlight,
    .display     = LCD_I2C_display,
    .cursor      = LCD_I2C_cursor,
    .blink       = LCD_I2C_blink,
    .create_char = LCD_I2C_create_char
};

/*** Internal I2C Nibble Strobes ***/
static void LCD_I2C_write_nibble(lcd2004_i2c_par* par, uint8_t upper_nibble, uint8_t rs_bit)
{
    uint8_t bus = (uint8_t)((upper_nibble & 0xF0U) | rs_bit | par->bl_mask);

    par->io.run->writebyte(&par->io.par, (uint8_t)(bus | LCD_BP_EN));
    _delay_us(1);
    par->io.run->writebyte(&par->io.par, (uint8_t)(bus & ~LCD_BP_EN));
    _delay_us(40);
}

static void LCD_I2C_send_byte(lcd2004_i2c_par* par, uint8_t val, uint8_t rs_bit)
{
    LCD_I2C_write_nibble(par, (uint8_t)(val & 0xF0U), rs_bit);
    LCD_I2C_write_nibble(par, (uint8_t)((val << 4) & 0xF0U), rs_bit);
}

/*** Constructor ***/
LCD2004_I2C_Handle lcd2004_i2c_enable(uint8_t i2c_addr, uint8_t twi_prescaler, uint8_t rows, uint8_t cols)
{
    uint8_t addr = (i2c_addr > 0U && i2c_addr < 128U) ? i2c_addr : LCD_I2C_ADDR_DEFAULT;

    LCD2004_I2C_Handle setup = {
        .par = {
            .io        = pcf8574_enable(addr, twi_prescaler),
            .rows      = (rows > 0U && rows <= 4U) ? rows : 4U,
            .cols      = (cols > 0U) ? cols : 20U,
            .cur_row   = 0U,
            .cur_col   = 0U,
            .bl_mask   = LCD_BP_BL,
            .disp_ctrl = LCD_CMD_DISP_ON
        },
        .run = &run_setup
    };

    // HD44780 4-Bit Power-On Reset Sequence over I2C
    _delay_ms(45);
    setup.par.io.run->writebyte(&setup.par.io.par, setup.par.bl_mask);
    _delay_ms(10);

    LCD_I2C_write_nibble(&setup.par, 0x30U, 0x00U);
    _delay_ms(5);
    LCD_I2C_write_nibble(&setup.par, 0x30U, 0x00U);
    _delay_us(150);
    LCD_I2C_write_nibble(&setup.par, 0x30U, 0x00U);
    _delay_us(150);
    LCD_I2C_write_nibble(&setup.par, 0x20U, 0x00U); // Switch to 4-bit mode
    _delay_us(150);

    LCD_I2C_command(&setup.par, LCD_CMD_4BIT_2LINE);
    LCD_I2C_command(&setup.par, LCD_CMD_DISP_OFF);
    LCD_I2C_clear(&setup.par);
    LCD_I2C_command(&setup.par, LCD_CMD_ENTRY_INC);
    LCD_I2C_command(&setup.par, setup.par.disp_ctrl);

    return setup;
}

/*** Procedure & Function Definition ***/
static void LCD_I2C_command(lcd2004_i2c_par* par, uint8_t cmd)
{
    LCD_I2C_send_byte(par, cmd, 0x00U);
}

static void LCD_I2C_clear(lcd2004_i2c_par* par)
{
    LCD_I2C_command(par, LCD_CMD_CLEAR);
    _delay_ms(2);
    par->cur_row = 0U;
    par->cur_col = 0U;
}

static void LCD_I2C_home(lcd2004_i2c_par* par)
{
    LCD_I2C_command(par, LCD_CMD_HOME);
    _delay_ms(2);
    par->cur_row = 0U;
    par->cur_col = 0U;
}

static void LCD_I2C_gotoxy(lcd2004_i2c_par* par, uint8_t row, uint8_t col)
{
    if(row >= par->rows) row = (uint8_t)(par->rows - 1U);
    if(col >= par->cols) col = (uint8_t)(par->cols - 1U);

    par->cur_row = row;
    par->cur_col = col;
    LCD_I2C_command(par, (uint8_t)(LCD_CMD_DDRAM_ADDR | (LCD_ROW_OFFSET[row] + col)));
}

static void LCD_I2C_putch(lcd2004_i2c_par* par, char c)
{
    if(c == '\n'){
        uint8_t next_row = (uint8_t)((par->cur_row + 1U) % par->rows);
        LCD_I2C_gotoxy(par, next_row, 0U);
        return;
    }
    if(c == '\r'){
        LCD_I2C_gotoxy(par, par->cur_row, 0U);
        return;
    }

    if(par->cur_col >= par->cols){
        uint8_t next_row = (uint8_t)((par->cur_row + 1U) % par->rows);
        LCD_I2C_gotoxy(par, next_row, 0U);
    }

    LCD_I2C_send_byte(par, (uint8_t)c, LCD_BP_RS);
    par->cur_col++;
}

static void LCD_I2C_puts(lcd2004_i2c_par* par, const char* s)
{
    if(!s) return;
    while(*s){
        LCD_I2C_putch(par, *s++);
    }
}

static void LCD_I2C_puts_at(lcd2004_i2c_par* par, uint8_t row, uint8_t col, const char* s)
{
    LCD_I2C_gotoxy(par, row, col);
    LCD_I2C_puts(par, s);
}

static void LCD_I2C_string_size(lcd2004_i2c_par* par, const char* s, uint8_t size)
{
    uint8_t pos = 0U;
    if(s){
        while(*s && pos < size){
            LCD_I2C_putch(par, *s++);
            pos++;
        }
    }
    while(pos < size){
        LCD_I2C_putch(par, ' ');
        pos++;
    }
}

static void LCD_I2C_put_int(lcd2004_i2c_par* par, int32_t num)
{
    char buf[12];
    uint8_t i = 0U;
    uint32_t val;

    if(num < 0){
        LCD_I2C_putch(par, '-');
        val = (uint32_t)(-(num + 1)) + 1UL;
    } else {
        val = (uint32_t)num;
    }

    if(val == 0UL){
        LCD_I2C_putch(par, '0');
        return;
    }

    while(val > 0UL && i < sizeof(buf)){
        buf[i++] = (char)('0' + (val % 10UL));
        val /= 10UL;
    }
    while(i > 0U){
        LCD_I2C_putch(par, buf[--i]);
    }
}

static void LCD_I2C_put_float(lcd2004_i2c_par* par, float num, uint8_t decimals)
{
    if(num < 0.0f){
        LCD_I2C_putch(par, '-');
        num = -num;
    }

    int32_t int_part = (int32_t)num;
    LCD_I2C_put_int(par, int_part);

    if(decimals > 0U){
        LCD_I2C_putch(par, '.');
        float frac = num - (float)int_part;
        for(uint8_t d = 0U; d < decimals; d++){
            frac *= 10.0f;
            uint8_t digit = (uint8_t)frac;
            LCD_I2C_putch(par, (char)('0' + (digit % 10U)));
            frac -= (float)digit;
        }
    }
}

static void LCD_I2C_backlight(lcd2004_i2c_par* par, uint8_t on)
{
    par->bl_mask = on ? LCD_BP_BL : 0x00U;
    par->io.run->writebyte(&par->io.par, par->bl_mask);
}

static void LCD_I2C_display(lcd2004_i2c_par* par, uint8_t on)
{
    if(on) par->disp_ctrl |=  0x04U;
    else   par->disp_ctrl &= ~0x04U;
    LCD_I2C_command(par, par->disp_ctrl);
}

static void LCD_I2C_cursor(lcd2004_i2c_par* par, uint8_t on)
{
    if(on) par->disp_ctrl |=  0x02U;
    else   par->disp_ctrl &= ~0x02U;
    LCD_I2C_command(par, par->disp_ctrl);
}

static void LCD_I2C_blink(lcd2004_i2c_par* par, uint8_t on)
{
    if(on) par->disp_ctrl |=  0x01U;
    else   par->disp_ctrl &= ~0x01U;
    LCD_I2C_command(par, par->disp_ctrl);
}

static void LCD_I2C_create_char(lcd2004_i2c_par* par, uint8_t slot, const uint8_t charmap[8])
{
    slot &= 0x07U;
    LCD_I2C_command(par, (uint8_t)(LCD_CMD_CGRAM_ADDR | (slot << 3)));
    for(uint8_t i = 0U; i < 8U; i++){
        LCD_I2C_send_byte(par, charmap[i], LCD_BP_RS);
    }
    LCD_I2C_gotoxy(par, par->cur_row, par->cur_col);
}

/*** EOF ***/

