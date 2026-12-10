/**********************************************************************
    DS1307 (I2C Real-Time Clock, Square-Wave & 56-Byte Battery NVRAM)
Author:   <sergio.salazar.santos@gmail.com>
License:  GNU General Public License
Hardware: Atmega324A (TWI / I2C)
Date:     10/12/2026
**********************************************************************/
/*** Library ***/
#include "ds1307.h"

/*** Procedure & Function Declaration ***/
static void DS1307_start(ds1307_par* par);
static void DS1307_stop(ds1307_par* par);
static uint8_t DS1307_is_running(ds1307_par* par);
static void DS1307_set_datetime(ds1307_par* par, const DS1307_DateTime* dt);
static void DS1307_get_datetime(ds1307_par* par);
static char* DS1307_format_iso(ds1307_par* par);
static void DS1307_set_sqw(ds1307_par* par, uint8_t sqw_mode);
static void DS1307_ram_write(ds1307_par* par, uint8_t offset, const uint8_t* src, uint8_t len);
static void DS1307_ram_read(ds1307_par* par, uint8_t offset, uint8_t* dst, uint8_t len);

/*** Shared V-Table ***/
static ds1307_run run_setup = {
    .start        = DS1307_start,
    .stop         = DS1307_stop,
    .is_running   = DS1307_is_running,
    .set_datetime = DS1307_set_datetime,
    .get_datetime = DS1307_get_datetime,
    .format_iso   = DS1307_format_iso,
    .set_sqw      = DS1307_set_sqw,
    .ram_write    = DS1307_ram_write,
    .ram_read     = DS1307_ram_read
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

static void DS1307_write_reg(TWI_Handler* bus, uint8_t addr, uint8_t reg, uint8_t val)
{
    bus->start();
    bus->connect(addr, TWI_WRITE);
    bus->master_write(reg);
    bus->master_write(val);
    bus->stop();
}

static uint8_t DS1307_read_reg(TWI_Handler* bus, uint8_t addr, uint8_t reg)
{
    bus->start();
    bus->connect(addr, TWI_WRITE);
    bus->master_write(reg);
    bus->start();
    bus->connect(addr, TWI_READ);
    uint8_t val = bus->master_read(TWI_NACK);
    bus->stop();
    return val;
}

/*** Constructor ***/
DS1307_Handle ds1307_enable(void)
{
    DS1307_Handle setup = {
        .par = {
            .twi      = twi(),
            .i2c_addr = DS1307_I2C_ADDR,
            .halted   = 0U,
            .dt       = {0, 0, 0, 1, 1, 1, 2026},
            .iso_str  = "2026-01-01 00:00:00"
        },
        .run = &run_setup
    };

    (void)DS1307_is_running(&setup.par);
    DS1307_get_datetime(&setup.par);
    return setup;
}

/*** Procedure & Function Definition ***/
static void DS1307_start(ds1307_par* par)
{
    // Clear CH (bit 7 of Seconds register 0x00) while preserving current seconds
    uint8_t sec = DS1307_read_reg(par->twi, par->i2c_addr, DS1307_REG_SECONDS);
    DS1307_write_reg(par->twi, par->i2c_addr, DS1307_REG_SECONDS, (uint8_t)(sec & 0x7FU));
    par->halted = 0U;
}

static void DS1307_stop(ds1307_par* par)
{
    // Set CH (bit 7 of Seconds register 0x00) to halt oscillator
    uint8_t sec = DS1307_read_reg(par->twi, par->i2c_addr, DS1307_REG_SECONDS);
    DS1307_write_reg(par->twi, par->i2c_addr, DS1307_REG_SECONDS, (uint8_t)(sec | 0x80U));
    par->halted = 1U;
}

static uint8_t DS1307_is_running(ds1307_par* par)
{
    uint8_t sec = DS1307_read_reg(par->twi, par->i2c_addr, DS1307_REG_SECONDS);
    par->halted = (sec & 0x80U) ? 1U : 0U;
    return par->halted ? 0U : 1U;
}

static void DS1307_set_datetime(ds1307_par* par, const DS1307_DateTime* dt)
{
    if(!dt) return;

    uint8_t yr = (uint8_t)(dt->year % 100U);

    par->twi->start();
    par->twi->connect(par->i2c_addr, TWI_WRITE);
    par->twi->master_write(DS1307_REG_SECONDS);
    par->twi->master_write((uint8_t)(dec_to_bcd(dt->seconds) & 0x7FU)); // CH = 0 (starts clock)
    par->twi->master_write((uint8_t)(dec_to_bcd(dt->minutes) & 0x7FU));
    par->twi->master_write((uint8_t)(dec_to_bcd(dt->hours)   & 0x3FU)); // Bit 6 = 0 -> 24-hour mode
    par->twi->master_write((uint8_t)(dt->weekday & 0x07U));
    par->twi->master_write((uint8_t)(dec_to_bcd(dt->day)     & 0x3FU));
    par->twi->master_write((uint8_t)(dec_to_bcd(dt->month)   & 0x1FU));
    par->twi->master_write(dec_to_bcd(yr));
    par->twi->stop();

    par->halted = 0U;
    par->dt     = *dt;
}

static void DS1307_get_datetime(ds1307_par* par)
{
    uint8_t raw[7];

    par->twi->start();
    par->twi->connect(par->i2c_addr, TWI_WRITE);
    par->twi->master_write(DS1307_REG_SECONDS);
    par->twi->start();
    par->twi->connect(par->i2c_addr, TWI_READ);

    for(uint8_t i = 0U; i < 6U; i++){
        raw[i] = par->twi->master_read(TWI_ACK);
    }
    raw[6] = par->twi->master_read(TWI_NACK);
    par->twi->stop();

    par->halted     = (raw[0] & 0x80U) ? 1U : 0U;
    par->dt.seconds = bcd_to_dec((uint8_t)(raw[0] & 0x7FU));
    par->dt.minutes = bcd_to_dec((uint8_t)(raw[1] & 0x7FU));

    // Normalize both 12-hour and 24-hour hardware modes to 0..23
    if(raw[2] & 0x40U){
        uint8_t hr12 = bcd_to_dec((uint8_t)(raw[2] & 0x1FU));
        uint8_t pm   = (raw[2] & 0x20U) ? 1U : 0U;
        if(hr12 == 12U) hr12 = 0U;
        par->dt.hours = pm ? (uint8_t)(hr12 + 12U) : hr12;
    } else {
        par->dt.hours = bcd_to_dec((uint8_t)(raw[2] & 0x3FU));
    }

    par->dt.weekday = (uint8_t)(raw[3] & 0x07U);
    par->dt.day     = bcd_to_dec((uint8_t)(raw[4] & 0x3FU));
    par->dt.month   = bcd_to_dec((uint8_t)(raw[5] & 0x1FU));
    par->dt.year    = 2000U + bcd_to_dec(raw[6]);
}

static char* DS1307_format_iso(ds1307_par* par)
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

static void DS1307_set_sqw(ds1307_par* par, uint8_t sqw_mode)
{
    DS1307_write_reg(par->twi, par->i2c_addr, DS1307_REG_CONTROL, sqw_mode);
}

static void DS1307_ram_write(ds1307_par* par, uint8_t offset, const uint8_t* src, uint8_t len)
{
    if(!src || offset >= DS1307_RAM_SIZE || len == 0U) return;
    if((offset + len) > DS1307_RAM_SIZE){
        len = (uint8_t)(DS1307_RAM_SIZE - offset);
    }

    par->twi->start();
    par->twi->connect(par->i2c_addr, TWI_WRITE);
    par->twi->master_write((uint8_t)(DS1307_REG_RAM_START + offset));
    for(uint8_t i = 0U; i < len; i++){
        par->twi->master_write(src[i]);
    }
    par->twi->stop();
}

static void DS1307_ram_read(ds1307_par* par, uint8_t offset, uint8_t* dst, uint8_t len)
{
    if(!dst || offset >= DS1307_RAM_SIZE || len == 0U) return;
    if((offset + len) > DS1307_RAM_SIZE){
        len = (uint8_t)(DS1307_RAM_SIZE - offset);
    }

    par->twi->start();
    par->twi->connect(par->i2c_addr, TWI_WRITE);
    par->twi->master_write((uint8_t)(DS1307_REG_RAM_START + offset));
    par->twi->start();
    par->twi->connect(par->i2c_addr, TWI_READ);
    for(uint8_t i = 0U; i < (len - 1U); i++){
        dst[i] = par->twi->master_read(TWI_ACK);
    }
    dst[len - 1U] = par->twi->master_read(TWI_NACK);
    par->twi->stop();
}

/*** EOF ***/

