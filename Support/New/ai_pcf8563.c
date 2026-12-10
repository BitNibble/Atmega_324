/**********************************************************************
    PCF8563 (I2C Real-Time Clock, Calendar, Alarm & Timer)
Author:   <sergio.salazar.santos@gmail.com>
License:  GNU General Public License
Hardware: Atmega324A (TWI / I2C)
Date:     10/12/2026
**********************************************************************/
/*** Library ***/
#include "pcf8563.h"

/*** Procedure & Function Declaration ***/
static void PCF8563_start(pcf8563_par* par);
static void PCF8563_stop(pcf8563_par* par);
static uint8_t PCF8563_is_valid(pcf8563_par* par);
static void PCF8563_set_datetime(pcf8563_par* par, const PCF8563_DateTime* dt);
static void PCF8563_get_datetime(pcf8563_par* par);
static char* PCF8563_format_iso(pcf8563_par* par);
static void PCF8563_set_alarm(pcf8563_par* par, uint8_t min, uint8_t hour, uint8_t day, uint8_t weekday, uint8_t int_enable);
static uint8_t PCF8563_alarm_triggered(pcf8563_par* par);
static void PCF8563_alarm_clear(pcf8563_par* par);
static void PCF8563_set_clkout(pcf8563_par* par, uint8_t freq_mode);
static void PCF8563_set_timer(pcf8563_par* par, uint8_t clk_mode, uint8_t count, uint8_t int_enable);
static uint8_t PCF8563_timer_triggered(pcf8563_par* par);
static void PCF8563_timer_clear(pcf8563_par* par);

/*** Shared V-Table ***/
static pcf8563_run run_setup = {
    .start           = PCF8563_start,
    .stop            = PCF8563_stop,
    .is_valid        = PCF8563_is_valid,
    .set_datetime    = PCF8563_set_datetime,
    .get_datetime    = PCF8563_get_datetime,
    .format_iso      = PCF8563_format_iso,
    .set_alarm       = PCF8563_set_alarm,
    .alarm_triggered = PCF8563_alarm_triggered,
    .alarm_clear     = PCF8563_alarm_clear,
    .set_clkout      = PCF8563_set_clkout,
    .set_timer       = PCF8563_set_timer,
    .timer_triggered = PCF8563_timer_triggered,
    .timer_clear     = PCF8563_timer_clear
};

/*** Internal BCD & I2C Helpers ***/
static uint8_t dec_to_bcd(uint8_t val)
{
    return (uint8_t)(((val / 10U) << 4) | (val % 10U));
}

static uint8_t bcd_to_dec(uint8_t bcd)
{
    return (uint8_t)(((bcd >> 4) * 10U) + (bcd & 0x0FU));
}

static void PCF8563_write_reg(uint8_t addr, uint8_t reg, uint8_t val)
{
    twi()->start();
    twi()->connect(addr, TWI_WRITE);
    twi()->master_write(reg);
    twi()->master_write(val);
    twi()->stop();
}

static uint8_t PCF8563_read_reg(uint8_t addr, uint8_t reg)
{
    twi()->start();
    twi()->connect(addr, TWI_WRITE);
    twi()->master_write(reg);
    twi()->start(); // Repeated start
    twi()->connect(addr, TWI_READ);
    uint8_t val = twi()->master_read(TWI_NACK);
    twi()->stop();
    return val;
}

/*** Constructor ***/
PCF8563_Handle pcf8563_enable(uint8_t i2c_addr)
{
    uint8_t addr = (i2c_addr > 0U && i2c_addr < 128U) ? i2c_addr : PCF8563_I2C_ADDR;

    // Ensure RTC oscillator is running (Control_status_1 = 0x00)
    PCF8563_write_reg(addr, PCF8563_REG_CTRL1, 0x00U);

    PCF8563_Handle setup = {
        .par = {
            .i2c_addr    = addr,
            .voltage_low = 0U,
            .dt          = {0, 0, 0, 1, 0, 1, 2026},
            .iso_str     = "2026-01-01 00:00:00"
        },
        .run = &run_setup
    };

    PCF8563_get_datetime(&setup.par);
    return setup;
}

/*** Procedure & Function Definition ***/
static void PCF8563_start(pcf8563_par* par)
{
    // Clear STOP bit (bit 5 of Control_status_1)
    uint8_t ctrl1 = PCF8563_read_reg(par->i2c_addr, PCF8563_REG_CTRL1);
    PCF8563_write_reg(par->i2c_addr, PCF8563_REG_CTRL1, (uint8_t)(ctrl1 & ~(1U << 5)));
}

static void PCF8563_stop(pcf8563_par* par)
{
    // Set STOP bit (bit 5 of Control_status_1)
    uint8_t ctrl1 = PCF8563_read_reg(par->i2c_addr, PCF8563_REG_CTRL1);
    PCF8563_write_reg(par->i2c_addr, PCF8563_REG_CTRL1, (uint8_t)(ctrl1 | (1U << 5)));
}

static uint8_t PCF8563_is_valid(pcf8563_par* par)
{
    uint8_t sec = PCF8563_read_reg(par->i2c_addr, PCF8563_REG_SECONDS);
    par->voltage_low = (sec & 0x80U) ? 1U : 0U;
    return par->voltage_low ? 0U : 1U;
}

static void PCF8563_set_datetime(pcf8563_par* par, const PCF8563_DateTime* dt)
{
    if(!dt) return;

    uint8_t year_2digit = (uint8_t)(dt->year % 100U);
    uint8_t century_bit = (dt->year >= 2000U) ? 0x00U : 0x80U;

    twi()->start();
    twi()->connect(par->i2c_addr, TWI_WRITE);
    twi()->master_write(PCF8563_REG_SECONDS);
    twi()->master_write((uint8_t)(dec_to_bcd(dt->seconds) & 0x7FU)); // Clears VL bit 7
    twi()->master_write((uint8_t)(dec_to_bcd(dt->minutes) & 0x7FU));
    twi()->master_write((uint8_t)(dec_to_bcd(dt->hours)   & 0x3FU));
    twi()->master_write((uint8_t)(dec_to_bcd(dt->day)     & 0x3FU));
    twi()->master_write((uint8_t)(dt->weekday & 0x07U));
    twi()->master_write((uint8_t)((dec_to_bcd(dt->month)  & 0x1FU) | century_bit));
    twi()->master_write(dec_to_bcd(year_2digit));
    twi()->stop();

    par->voltage_low = 0U;
    par->dt = *dt;
}

static void PCF8563_get_datetime(pcf8563_par* par)
{
    uint8_t raw[7];

    twi()->start();
    twi()->connect(par->i2c_addr, TWI_WRITE);
    twi()->master_write(PCF8563_REG_SECONDS);
    twi()->start();
    twi()->connect(par->i2c_addr, TWI_READ);

    for(uint8_t i = 0; i < 6U; i++){
        raw[i] = twi()->master_read(TWI_ACK);
    }
    raw[6] = twi()->master_read(TWI_NACK);
    twi()->stop();

    par->voltage_low = (raw[0] & 0x80U) ? 1U : 0U;
    par->dt.seconds  = bcd_to_dec((uint8_t)(raw[0] & 0x7FU));
    par->dt.minutes  = bcd_to_dec((uint8_t)(raw[1] & 0x7FU));
    par->dt.hours    = bcd_to_dec((uint8_t)(raw[2] & 0x3FU));
    par->dt.day      = bcd_to_dec((uint8_t)(raw[3] & 0x3FU));
    par->dt.weekday  = (uint8_t)(raw[4] & 0x07U);
    par->dt.month    = bcd_to_dec((uint8_t)(raw[5] & 0x1FU));
    uint16_t base_yr = (raw[5] & 0x80U) ? 1900U : 2000U;
    par->dt.year     = base_yr + bcd_to_dec(raw[6]);
}

static char* PCF8563_format_iso(pcf8563_par* par)
{
    uint16_t y = par->dt.year;
    par->iso_str[0]  = (char)('0' + ((y / 1000U) % 10U));
    par->iso_str[1]  = (char)('0' + ((y / 100U)  % 10U));
    par->iso_str[2]  = (char)('0' + ((y / 10U)   % 10U));
    par->iso_str[3]  = (char)('0' + (y % 10U));
    par->iso_str[4]  = '-';
    par->iso_str[5]  = (char)('0' + (par->dt.month   / 10U));
    par->iso_str[6]  = (char)('0' + (par->dt.month   % 10U));
    par->iso_str[7]  = '-';
    par->iso_str[8]  = (char)('0' + (par->dt.day     / 10U));
    par->iso_str[9]  = (char)('0' + (par->dt.day     % 10U));
    par->iso_str[10] = ' ';
    par->iso_str[11] = (char)('0' + (par->dt.hours   / 10U));
    par->iso_str[12] = (char)('0' + (par->dt.hours   % 10U));
    par->iso_str[13] = ':';
    par->iso_str[14] = (char)('0' + (par->dt.minutes / 10U));
    par->iso_str[15] = (char)('0' + (par->dt.minutes % 10U));
    par->iso_str[16] = ':';
    par->iso_str[17] = (char)('0' + (par->dt.seconds / 10U));
    par->iso_str[18] = (char)('0' + (par->dt.seconds % 10U));
    par->iso_str[19] = '\0';
    return par->iso_str;
}

static void PCF8563_set_alarm(pcf8563_par* par, uint8_t min, uint8_t hour, uint8_t day, uint8_t weekday, uint8_t int_enable)
{
    // Bit 7 (AE) = 0 enables comparison; AE = 1 (0x80) ignores that field
    uint8_t r_min  = (min     == PCF8563_ALARM_IGNORE) ? 0x80U : (uint8_t)(dec_to_bcd(min)     & 0x7FU);
    uint8_t r_hour = (hour    == PCF8563_ALARM_IGNORE) ? 0x80U : (uint8_t)(dec_to_bcd(hour)    & 0x3FU);
    uint8_t r_day  = (day     == PCF8563_ALARM_IGNORE) ? 0x80U : (uint8_t)(dec_to_bcd(day)     & 0x3FU);
    uint8_t r_wday = (weekday == PCF8563_ALARM_IGNORE) ? 0x80U : (uint8_t)(weekday & 0x07U);

    twi()->start();
    twi()->connect(par->i2c_addr, TWI_WRITE);
    twi()->master_write(PCF8563_REG_ALARM_MIN);
    twi()->master_write(r_min);
    twi()->master_write(r_hour);
    twi()->master_write(r_day);
    twi()->master_write(r_wday);
    twi()->stop();

    // Update AIE (bit 1 of Control_status_2) and clear AF (bit 3)
    uint8_t ctrl2 = PCF8563_read_reg(par->i2c_addr, PCF8563_REG_CTRL2);
    ctrl2 &= (uint8_t)~((1U << 3) | (1U << 1)); // Clear AF and AIE
    if(int_enable){
        ctrl2 |= (1U << 1);
    }
    PCF8563_write_reg(par->i2c_addr, PCF8563_REG_CTRL2, ctrl2);
}

static uint8_t PCF8563_alarm_triggered(pcf8563_par* par)
{
    uint8_t ctrl2 = PCF8563_read_reg(par->i2c_addr, PCF8563_REG_CTRL2);
    return (ctrl2 & (1U << 3)) ? 1U : 0U; // AF = bit 3
}

static void PCF8563_alarm_clear(pcf8563_par* par)
{
    uint8_t ctrl2 = PCF8563_read_reg(par->i2c_addr, PCF8563_REG_CTRL2);
    PCF8563_write_reg(par->i2c_addr, PCF8563_REG_CTRL2, (uint8_t)(ctrl2 & ~(1U << 3)));
}

static void PCF8563_set_clkout(pcf8563_par* par, uint8_t freq_mode)
{
    PCF8563_write_reg(par->i2c_addr, PCF8563_REG_CLKOUT, freq_mode);
}

static void PCF8563_set_timer(pcf8563_par* par, uint8_t clk_mode, uint8_t count, uint8_t int_enable)
{
    PCF8563_write_reg(par->i2c_addr, PCF8563_REG_TIMER_CTRL, 0x00U); // Stop timer first
    PCF8563_write_reg(par->i2c_addr, PCF8563_REG_TIMER_VAL, count);

    uint8_t ctrl2 = PCF8563_read_reg(par->i2c_addr, PCF8563_REG_CTRL2);
    ctrl2 &= (uint8_t)~((1U << 2) | (1U << 0)); // Clear TF (bit 2) and TIE (bit 0)
    if(int_enable){
        ctrl2 |= (1U << 0);
    }
    PCF8563_write_reg(par->i2c_addr, PCF8563_REG_CTRL2, ctrl2);
    PCF8563_write_reg(par->i2c_addr, PCF8563_REG_TIMER_CTRL, clk_mode);
}

static uint8_t PCF8563_timer_triggered(pcf8563_par* par)
{
    uint8_t ctrl2 = PCF8563_read_reg(par->i2c_addr, PCF8563_REG_CTRL2);
    return (ctrl2 & (1U << 2)) ? 1U : 0U; // TF = bit 2
}

static void PCF8563_timer_clear(pcf8563_par* par)
{
    uint8_t ctrl2 = PCF8563_read_reg(par->i2c_addr, PCF8563_REG_CTRL2);
    PCF8563_write_reg(par->i2c_addr, PCF8563_REG_CTRL2, (uint8_t)(ctrl2 & ~(1U << 2)));
}

/*** EOF ***/

