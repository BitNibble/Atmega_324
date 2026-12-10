/**********************************************************************
    DS3231 (High-Precision TCXO I2C RTC + On-Board AT24C32 EEPROM)
Author:   <sergio.salazar.santos@gmail.com>
License:  GNU General Public License
Hardware: Atmega324A (TWI / I2C)
Date:     10/12/2026
**********************************************************************/
/*** Library ***/
#include "ds3231.h"

/*** Procedure & Function Declaration ***/
static uint8_t DS3231_is_valid(ds3231_par* par);
static void DS3231_set_datetime(ds3231_par* par, const DS3231_DateTime* dt);
static void DS3231_get_datetime(ds3231_par* par);
static char* DS3231_format_iso(ds3231_par* par);
static float DS3231_get_temperature(ds3231_par* par);
static void DS3231_set_sqw(ds3231_par* par, uint8_t enable, uint8_t freq_bits);
static void DS3231_set_alarm1(ds3231_par* par, uint8_t sec, uint8_t min, uint8_t hour, uint8_t day_or_date, uint8_t is_weekday, uint8_t int_enable);
static void DS3231_set_alarm2(ds3231_par* par, uint8_t min, uint8_t hour, uint8_t day_or_date, uint8_t is_weekday, uint8_t int_enable);
static uint8_t DS3231_alarm_flags(ds3231_par* par);
static void DS3231_alarm_clear(ds3231_par* par, uint8_t alarm_mask);
static void DS3231_eeprom_write(ds3231_par* par, uint16_t mem_addr, uint8_t data);
static uint8_t DS3231_eeprom_read(ds3231_par* par, uint16_t mem_addr);

/*** Shared V-Table ***/
static ds3231_run run_setup = {
    .is_valid        = DS3231_is_valid,
    .set_datetime    = DS3231_set_datetime,
    .get_datetime    = DS3231_get_datetime,
    .format_iso      = DS3231_format_iso,
    .get_temperature = DS3231_get_temperature,
    .set_sqw         = DS3231_set_sqw,
    .set_alarm1      = DS3231_set_alarm1,
    .set_alarm2      = DS3231_set_alarm2,
    .alarm_flags     = DS3231_alarm_flags,
    .alarm_clear     = DS3231_alarm_clear,
    .eeprom_write    = DS3231_eeprom_write,
    .eeprom_read     = DS3231_eeprom_read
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

static void DS3231_write_reg(uint8_t addr, uint8_t reg, uint8_t val)
{
    twi()->start();
    twi()->connect(addr, TWI_WRITE);
    twi()->master_write(reg);
    twi()->master_write(val);
    twi()->stop();
}

static uint8_t DS3231_read_reg(uint8_t addr, uint8_t reg)
{
    twi()->start();
    twi()->connect(addr, TWI_WRITE);
    twi()->master_write(reg);
    twi()->start();
    twi()->connect(addr, TWI_READ);
    uint8_t val = twi()->master_read(TWI_NACK);
    twi()->stop();
    return val;
}

/*** Constructor ***/
DS3231_Handle ds3231_enable(uint8_t rtc_addr, uint8_t eeprom_addr)
{
    uint8_t r_addr = (rtc_addr    > 0U && rtc_addr    < 128U) ? rtc_addr    : DS3231_I2C_ADDR;
    uint8_t e_addr = (eeprom_addr > 0U && eeprom_addr < 128U) ? eeprom_addr : AT24C32_I2C_ADDR;

    // Ensure EOSC (bit 7 of Control 0x0E) is 0 so oscillator runs on VBAT too
    uint8_t ctrl = DS3231_read_reg(r_addr, DS3231_REG_CONTROL);
    DS3231_write_reg(r_addr, DS3231_REG_CONTROL, (uint8_t)(ctrl & ~(1U << 7)));

    DS3231_Handle setup = {
        .par = {
            .rtc_addr    = r_addr,
            .eeprom_addr = e_addr,
            .osf_flag    = 0U,
            .temperature = 0.0f,
            .dt          = {0, 0, 0, 1, 1, 1, 2026},
            .iso_str     = "2026-01-01 00:00:00"
        },
        .run = &run_setup
    };

    (void)DS3231_is_valid(&setup.par);
    DS3231_get_datetime(&setup.par);
    (void)DS3231_get_temperature(&setup.par);
    return setup;
}

/*** Procedure & Function Definition ***/
static uint8_t DS3231_is_valid(ds3231_par* par)
{
    uint8_t status = DS3231_read_reg(par->rtc_addr, DS3231_REG_STATUS);
    par->osf_flag = (status & (1U << 7)) ? 1U : 0U; // OSF = bit 7
    return par->osf_flag ? 0U : 1U;
}

static void DS3231_set_datetime(ds3231_par* par, const DS3231_DateTime* dt)
{
    if(!dt) return;

    uint8_t year_2digit = (uint8_t)(dt->year % 100U);
    uint8_t century_bit = (dt->year >= 2100U) ? 0x80U : 0x00U;

    twi()->start();
    twi()->connect(par->rtc_addr, TWI_WRITE);
    twi()->master_write(DS3231_REG_SECONDS);
    twi()->master_write((uint8_t)(dec_to_bcd(dt->seconds) & 0x7FU));
    twi()->master_write((uint8_t)(dec_to_bcd(dt->minutes) & 0x7FU));
    twi()->master_write((uint8_t)(dec_to_bcd(dt->hours)   & 0x3FU)); // Bit 6 = 0 -> 24-hour mode
    twi()->master_write((uint8_t)(dt->weekday & 0x07U));
    twi()->master_write((uint8_t)(dec_to_bcd(dt->day)     & 0x3FU));
    twi()->master_write((uint8_t)((dec_to_bcd(dt->month)  & 0x1FU) | century_bit));
    twi()->master_write(dec_to_bcd(year_2digit));
    twi()->stop();

    // Clear OSF (bit 7 of Status register 0x0F)
    uint8_t status = DS3231_read_reg(par->rtc_addr, DS3231_REG_STATUS);
    DS3231_write_reg(par->rtc_addr, DS3231_REG_STATUS, (uint8_t)(status & ~(1U << 7)));

    par->osf_flag = 0U;
    par->dt = *dt;
}

static void DS3231_get_datetime(ds3231_par* par)
{
    uint8_t raw[7];

    twi()->start();
    twi()->connect(par->rtc_addr, TWI_WRITE);
    twi()->master_write(DS3231_REG_SECONDS);
    twi()->start();
    twi()->connect(par->rtc_addr, TWI_READ);

    for(uint8_t i = 0; i < 6U; i++){
        raw[i] = twi()->master_read(TWI_ACK);
    }
    raw[6] = twi()->master_read(TWI_NACK);
    twi()->stop();

    par->dt.seconds = bcd_to_dec((uint8_t)(raw[0] & 0x7FU));
    par->dt.minutes = bcd_to_dec((uint8_t)(raw[1] & 0x7FU));

    // Handle both 24-hour and 12-hour hardware modes cleanly
    if(raw[2] & 0x40U){
        uint8_t hr12 = bcd_to_dec((uint8_t)(raw[2] & 0x1FU));
        uint8_t pm   = (raw[2] & 0x20U) ? 1U : 0U;
        if(hr12 == 12U) hr12 = 0U;
        par->dt.hours = pm ? (uint8_t)(hr12 + 12U) : hr12;
    } else {
        par->dt.hours = bcd_to_dec((uint8_t)(raw[2] & 0x3FU));
    }

    par->dt.weekday  = (uint8_t)(raw[3] & 0x07U);
    par->dt.day      = bcd_to_dec((uint8_t)(raw[4] & 0x3FU));
    par->dt.month    = bcd_to_dec((uint8_t)(raw[5] & 0x1FU));
    uint16_t base_yr = (raw[5] & 0x80U) ? 2100U : 2000U;
    par->dt.year     = base_yr + bcd_to_dec(raw[6]);
}

static char* DS3231_format_iso(ds3231_par* par)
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

static float DS3231_get_temperature(ds3231_par* par)
{
    twi()->start();
    twi()->connect(par->rtc_addr, TWI_WRITE);
    twi()->master_write(DS3231_REG_TEMP_MSB);
    twi()->start();
    twi()->connect(par->rtc_addr, TWI_READ);
    int8_t msb  = (int8_t)twi()->master_read(TWI_ACK);
    uint8_t lsb = twi()->master_read(TWI_NACK);
    twi()->stop();

    par->temperature = (float)msb + ((float)(lsb >> 6) * 0.25f);
    return par->temperature;
}

static void DS3231_set_sqw(ds3231_par* par, uint8_t enable, uint8_t freq_bits)
{
    uint8_t ctrl = DS3231_read_reg(par->rtc_addr, DS3231_REG_CONTROL);
    ctrl &= (uint8_t)~((1U << 4) | (1U << 3) | (1U << 2)); // Clear RS2, RS1, INTCN
    if(enable){
        ctrl |= (freq_bits & 0x18U); // INTCN = 0 outputs square wave on INT/SQW pin
    } else {
        ctrl |= (1U << 2); // INTCN = 1 disables square wave (alarm interrupt mode)
    }
    DS3231_write_reg(par->rtc_addr, DS3231_REG_CONTROL, ctrl);
}

static void DS3231_set_alarm1(ds3231_par* par, uint8_t sec, uint8_t min, uint8_t hour, uint8_t day_or_date, uint8_t is_weekday, uint8_t int_enable)
{
    uint8_t r_sec  = (sec         == DS3231_ALARM_IGNORE) ? 0x80U : (uint8_t)(dec_to_bcd(sec)         & 0x7FU);
    uint8_t r_min  = (min         == DS3231_ALARM_IGNORE) ? 0x80U : (uint8_t)(dec_to_bcd(min)         & 0x7FU);
    uint8_t r_hour = (hour        == DS3231_ALARM_IGNORE) ? 0x80U : (uint8_t)(dec_to_bcd(hour)        & 0x3FU);
    uint8_t r_dd   = (day_or_date == DS3231_ALARM_IGNORE) ? 0x80U : (uint8_t)((dec_to_bcd(day_or_date) & 0x3FU) | (is_weekday ? 0x40U : 0x00U));

    twi()->start();
    twi()->connect(par->rtc_addr, TWI_WRITE);
    twi()->master_write(DS3231_REG_A1_SECONDS);
    twi()->master_write(r_sec);
    twi()->master_write(r_min);
    twi()->master_write(r_hour);
    twi()->master_write(r_dd);
    twi()->stop();

    DS3231_alarm_clear(par, 0x01U);

    uint8_t ctrl = DS3231_read_reg(par->rtc_addr, DS3231_REG_CONTROL);
    if(int_enable){
        ctrl |= (1U << 2) | (1U << 0); // INTCN = 1, A1IE = 1
    } else {
        ctrl &= (uint8_t)~(1U << 0);
    }
    DS3231_write_reg(par->rtc_addr, DS3231_REG_CONTROL, ctrl);
}

static void DS3231_set_alarm2(ds3231_par* par, uint8_t min, uint8_t hour, uint8_t day_or_date, uint8_t is_weekday, uint8_t int_enable)
{
    uint8_t r_min  = (min         == DS3231_ALARM_IGNORE) ? 0x80U : (uint8_t)(dec_to_bcd(min)         & 0x7FU);
    uint8_t r_hour = (hour        == DS3231_ALARM_IGNORE) ? 0x80U : (uint8_t)(dec_to_bcd(hour)        & 0x3FU);
uint8_t r_dd   = (day_or_date == DS3231_ALARM_IGNORE) ? 0x80U : (uint8_t)((dec_to_bcd(day_or_date) & 0x3FU) | (is_weekday ? 0x40U : 0x00U));
twi()->start();
twi()->connect(par->rtc_addr, TWI_WRITE);
twi()->master_write(DS3231_REG_A2_MINUTES);
twi()->master_write(r_min);
twi()->master_write(r_hour);
twi()->master_write(r_dd);
twi()->stop();
DS3231_alarm_clear(par, 0x02U);
uint8_t ctrl = DS3231_read_reg(par->rtc_addr, DS3231_REG_CONTROL);
if(int_enable){
ctrl |= (1U << 2) | (1U << 1); // INTCN = 1, A2IE = 1
} else {
ctrl &= (uint8_t)~(1U << 1);
}
DS3231_write_reg(par->rtc_addr, DS3231_REG_CONTROL, ctrl);
}
static uint8_t DS3231_alarm_flags(ds3231_par* par)
{
return (uint8_t)(DS3231_read_reg(par->rtc_addr, DS3231_REG_STATUS) & 0x03U);
}
static void DS3231_alarm_clear(ds3231_par* par, uint8_t alarm_mask)
{
uint8_t status = DS3231_read_reg(par->rtc_addr, DS3231_REG_STATUS);
DS3231_write_reg(par->rtc_addr, DS3231_REG_STATUS, (uint8_t)(status & ~(alarm_mask & 0x03U)));
}
static void DS3231_eeprom_write(ds3231_par* par, uint16_t mem_addr, uint8_t data)
{
mem_addr &= 0x0FFFU; // 4096 bytes (0x000..0xFFF)
twi()->start();
twi()->connect(par->eeprom_addr, TWI_WRITE);
twi()->master_write((uint8_t)(mem_addr >> 8));
twi()->master_write((uint8_t)(mem_addr & 0xFFU));
twi()->master_write(data);
twi()->stop();
_delay_ms(5); // AT24C32 internal page write cycle time
}
static uint8_t DS3231_eeprom_read(ds3231_par* par, uint16_t mem_addr)
{
mem_addr &= 0x0FFFU;
twi()->start();
twi()->connect(par->eeprom_addr, TWI_WRITE);
twi()->master_write((uint8_t)(mem_addr >> 8));
twi()->master_write((uint8_t)(mem_addr & 0xFFU));
twi()->start();
twi()->connect(par->eeprom_addr, TWI_READ);
uint8_t val = twi()->master_read(TWI_NACK);
twi()->stop();
return val;
}
/*** EOF ***/

