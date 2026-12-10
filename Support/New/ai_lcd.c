/**********************************************************************
    LCD (HD44780 4-Bit Parallel 16x2 / 20x4 Character Display)
Author:   <sergio.salazar.santos@gmail.com>
License:  GNU General Public License
Hardware: Atmega324A
Date:     10/12/2026
**********************************************************************/
/*** Library ***/
#include "lcd.h"

/*** Procedure & Function Declaration ***/
static void LCD_command(lcd_par* par, uint8_t cmd);
static void LCD_clear(lcd_par* par);
static void LCD_home(lcd_par* par);
static void LCD_gotoxy(lcd_par* par, uint8_t row, uint8_t col);
static void LCD_putch(lcd_par* par, char c);
static void LCD_puts(lcd_par* par, const char* s);
static void LCD_puts_at(lcd_par* par, uint8_t row, uint8_t col, const char* s);
static void LCD_put_int(lcd_par* par, int32_t num);
static void LCD_put_float(lcd_par* par, float num, uint8_t decimals);
static void LCD_display(lcd_par* par, uint8_t on);
static void LCD_cursor(lcd_par* par, uint8_t on);
static void LCD_blink(lcd_par* par, uint8_t on);
static void LCD_create_char(lcd_par* par, uint8_t slot, const uint8_t charmap[8]);

/*** Shared V-Table ***/
static lcd_run run_setup = {
    .command     = LCD_command,
    .clear       = LCD_clear,
    .home        = LCD_home,
    .gotoxy      = LCD_gotoxy,
    .putch       = LCD_putch,
    .puts        = LCD_puts,
    .puts_at     = LCD_puts_at,
    .put_int     = LCD_put_int,
    .put_float   = LCD_put_float,
    .display     = LCD_display,
    .cursor      = LCD_cursor,
    .blink       = LCD_blink,
    .create_char = LCD_create_char
};

/*** Internal Low-Level Helpers ***/
static void LCD_pulse_en(lcd_par* par)
{
    par->gpio->port.var |= par->en_mask;
    _delay_us(1);
    par->gpio->port.var &= ~par->en_mask;
    _delay_us(1);
}

static void LCD_write_nibble(lcd_par* par, uint8_t nibble)
{
    par->gpio->port.var &= ~par->data_mask;
    if(nibble & 0x01U) par->gpio->port.var |= par->d4_mask;
    if(nibble & 0x02U) par->gpio->port.var |= par->d5_mask;
    if(nibble & 0x04U) par->gpio->port.var |= par->d6_mask;
    if(nibble & 0x08U) par->gpio->port.var |= par->d7_mask;
    LCD_pulse_en(par);
}

static void LCD_wait_busy(lcd_par* par)
{
    if(par->rw_mask){
        uint8_t busy = 1U;
        uint16_t timeout = 5000U;

        // Switch D4..D7 to inputs, set RS=0, RW=1
        par->gpio->ddr.var  &= ~par->data_mask;
        par->gpio->port.var &= ~par->rs_mask;
        par->gpio->port.var |=  par->rw_mask;

        while(busy && --timeout){
            par->gpio->port.var |= par->en_mask;
            _delay_us(1);
            busy = (par->gpio->pin.var & par->d7_mask) ? 1U : 0U;
            par->gpio->port.var &= ~par->en_mask;
            _delay_us(1);

            // Second dummy clock pulse for lower nibble in 4-bit mode
            LCD_pulse_en(par);
        }

        // Restore RW=0 and D4..D7 as outputs
        par->gpio->port.var &= ~par->rw_mask;
        par->gpio->ddr.var  |=  par->data_mask;
    } else {
        _delay_us(50);
    }
}

static void LCD_send_byte(lcd_par* par, uint8_t val, uint8_t is_data)
{
    LCD_wait_busy(par);

    if(par->rw_mask){
        par->gpio->port.var &= ~par->rw_mask;
    }
    if(is_data){
        par->gpio->port.var |= par->rs_mask;
    } else {
        par->gpio->port.var &= ~par->rs_mask;
    }

    LCD_write_nibble(par, (uint8_t)(val >> 4));
    LCD_write_nibble(par, (uint8_t)(val & 0x0FU));
}

/*** Constructor ***/
LCD_Handle lcd_enable(
    Atmega324A_GpioRegister* gpio,
    uint8_t rs_bit,
    uint8_t rw_bit,
    uint8_t en_bit,
    uint8_t d4_bit,
    uint8_t d5_bit,
    uint8_t d6_bit,
    uint8_t d7_bit,
    uint8_t rows,
    uint8_t cols
)
{
    uint8_t rs_m = (uint8_t)(1U << (rs_bit & 0x07));
    uint8_t rw_m = (rw_bit < 8U) ? (uint8_t)(1U << rw_bit) : 0U;
    uint8_t en_m = (uint8_t)(1U << (en_bit & 0x07));
    uint8_t d4_m = (uint8_t)(1U << (d4_bit & 0x07));
    uint8_t d5_m = (uint8_t)(1U << (d5_bit & 0x07));
    uint8_t d6_m = (uint8_t)(1U << (d6_bit & 0x07));
    uint8_t d7_m = (uint8_t)(1U << (d7_bit & 0x07));
    uint8_t dm   = (uint8_t)(d4_m | d5_m | d6_m | d7_m);

    gpio->ddr.var  |=  (rs_m | rw_m | en_m | dm);
    gpio->port.var &= ~(rs_m | rw_m | en_m | dm);

    LCD_Handle setup = {
        .par = {
            .gpio      = gpio,
            .rs_mask   = rs_m,
            .rw_mask   = rw_m,
            .en_mask   = en_m,
            .d4_mask   = d4_m,
            .d5_mask   = d5_m,
            .d6_mask   = d6_m,
            .d7_mask   = d7_m,
            .data_mask = dm,
            .rows      = (rows > 0U) ? rows : 4U,
            .cols      = (cols > 0U) ? cols : 20U,
            .disp_ctrl = LCD_CMD_DISP_ON
        },
        .run = &run_setup
    };

    // HD44780 Power-On Reset 4-bit initialization sequence
    _delay_ms(45);
    LCD_write_nibble(&setup.par, 0x03U);
    _delay_ms(5);
    LCD_write_nibble(&setup.par, 0x03U);
    _delay_us(150);
    LCD_write_nibble(&setup.par, 0x03U);
    _delay_us(150);
    LCD_write_nibble(&setup.par, 0x02U); // Switch to 4-bit interface
    _delay_us(150);

    LCD_command(&setup.par, LCD_CMD_4BIT_2LINE);
    LCD_command(&setup.par, LCD_CMD_DISP_OFF);
    LCD_clear(&setup.par);
    LCD_command(&setup.par, LCD_CMD_ENTRY_INC);
    LCD_command(&setup.par, setup.par.disp_ctrl);

    return setup;
}

/*** Procedure & Function Definition ***/
static void LCD_command(lcd_par* par, uint8_t cmd)
{
    LCD_send_byte(par, cmd, 0U);
}

static void LCD_clear(lcd_par* par)
{
    LCD_command(par, LCD_CMD_CLEAR);
    if(!par->rw_mask){
        _delay_ms(2);
    }
}

static void LCD_home(lcd_par* par)
{
    LCD_command(par, LCD_CMD_HOME);
    if(!par->rw_mask){
        _delay_ms(2);
    }
}

static void LCD_gotoxy(lcd_par* par, uint8_t row, uint8_t col)
{
    static const uint8_t row_offsets[4] = {0x00U, 0x40U, 0x14U, 0x54U};
    if(row >= par->rows) row = (uint8_t)(par->rows - 1U);
    if(col >= par->cols) col = (uint8_t)(par->cols - 1U);

    LCD_command(par, (uint8_t)(LCD_CMD_DDRAM_ADDR | (row_offsets[row] + col)));
}

static void LCD_putch(lcd_par* par, char c)
{
    LCD_send_byte(par, (uint8_t)c, 1U);
}

static void LCD_puts(lcd_par* par, const char* s)
{
    if(!s) return;
    while(*s){
        LCD_putch(par, *s++);
    }
}

static void LCD_puts_at(lcd_par* par, uint8_t row, uint8_t col, const char* s)
{
    LCD_gotoxy(par, row, col);
    LCD_puts(par, s);
}

static void LCD_put_int(lcd_par* par, int32_t num)
{
    char buf[12];
    uint8_t i = 0U;
    uint32_t val;

    if(num < 0){
        LCD_putch(par, '-');
        val = (uint32_t)(-(num + 1)) + 1UL;
    } else {
        val = (uint32_t)num;
    }

    if(val == 0UL){
        LCD_putch(par, '0');
        return;
    }

    while(val > 0UL && i < sizeof(buf)){
        buf[i++] = (char)('0' + (val % 10UL));
        val /= 10UL;
    }
    while(i > 0U){
        LCD_putch(par, buf[--i]);
    }
}

static void LCD_put_float(lcd_par* par, float num, uint8_t decimals)
{
    if(num < 0.0f){
        LCD_putch(par, '-');
        num = -num;
    }

    int32_t int_part = (int32_t)num;
    LCD_put_int(par, int_part);

    if(decimals > 0U){
        LCD_putch(par, '.');
        float frac = num - (float)int_part;
        for(uint8_t d = 0; d < decimals; d++){
            frac *= 10.0f;
            uint8_t digit = (uint8_t)frac;
            LCD_putch(par, (char)('0' + (digit % 10U)));
            frac -= (float)digit;
        }
    }
}

static void LCD_display(lcd_par* par, uint8_t on)
{
    if(on) par->disp_ctrl |=  0x04U;
    else   par->disp_ctrl &= ~0x04U;
    LCD_command(par, par->disp_ctrl);
}

static void LCD_cursor(lcd_par* par, uint8_t on)
{
    if(on) par->disp_ctrl |=  0x02U;
    else   par->disp_ctrl &= ~0x02U;
    LCD_command(par, par->disp_ctrl);
}

static void LCD_blink(lcd_par* par, uint8_t on)
{
    if(on) par->disp_ctrl |=  0x01U;
    else   par->disp_ctrl &= ~0x01U;
    LCD_command(par, par->disp_ctrl);
}

static void LCD_create_char(lcd_par* par, uint8_t slot, const uint8_t charmap[8])
{
    slot &= 0x07U;
    LCD_command(par, (uint8_t)(LCD_CMD_CGRAM_ADDR | (slot << 3)));
    for(uint8_t i = 0; i < 8U; i++){
        LCD_putch(par, (char)charmap[i]);
    }
    LCD_gotoxy(par, 0U, 0U);
}

/*** EOF ***/

