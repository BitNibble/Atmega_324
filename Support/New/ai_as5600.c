/**********************************************************************
    AS5600 (12-Bit Contactless Magnetic Rotary Position Sensor)
Author:   <sergio.salazar.santos@gmail.com>
License:  GNU General Public License
Hardware: Atmega324A (TWI / I2C)
Date:     10/12/2026
**********************************************************************/
/*** Library ***/
#include "as5600.h"

/*** Procedure & Function Declaration ***/
static uint16_t AS5600_read(as5600_par* par);
static void AS5600_set_zero_here(as5600_par* par);
static void AS5600_reset_turns(as5600_par* par);
static uint8_t AS5600_magnet_status(as5600_par* par);
static uint8_t AS5600_is_magnet_ok(as5600_par* par);
static uint8_t AS5600_read_agc(as5600_par* par);
static uint16_t AS5600_read_magnitude(as5600_par* par);
static void AS5600_set_config(as5600_par* par, uint16_t conf);

/*** Shared V-Table ***/
static as5600_run run_setup = {
    .read           = AS5600_read,
    .set_zero_here  = AS5600_set_zero_here,
    .reset_turns    = AS5600_reset_turns,
    .magnet_status  = AS5600_magnet_status,
    .is_magnet_ok   = AS5600_is_magnet_ok,
    .read_agc       = AS5600_read_agc,
    .read_magnitude = AS5600_read_magnitude,
    .set_config     = AS5600_set_config
};

/*** Internal I2C Helpers ***/
static uint8_t AS5600_read_reg8(TWI_Handler* bus, uint8_t addr, uint8_t reg)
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

static uint16_t AS5600_read_reg16(TWI_Handler* bus, uint8_t addr, uint8_t reg_h)
{
    bus->start();
    bus->connect(addr, TWI_WRITE);
    bus->master_write(reg_h);
    bus->start();
    bus->connect(addr, TWI_READ);
    uint8_t msb = bus->master_read(TWI_ACK);
    uint8_t lsb = bus->master_read(TWI_NACK);
    bus->stop();
    return ((uint16_t)msb << 8) | lsb;
}

/*** Constructor ***/
AS5600_Handle as5600_enable(void)
{
    TWI_Handler* bus = twi();

    AS5600_Handle setup = {
        .par = {
            .twi          = bus,
            .i2c_addr     = AS5600_I2C_ADDR,
            .raw_angle    = 0U,
            .zero_offset  = 0U,
            .angle_counts = 0U,
            .prev_counts  = 0U,
            .turns        = 0,
            .total_counts = 0L,
            .angle_deg    = 0.0f,
            .total_deg    = 0.0f,
            .status       = 0U,
            .agc          = 0U,
            .magnitude    = 0U
        },
        .run = &run_setup
    };

    // Seed initial angle & diagnostics so startup doesn't trigger a false turn wrap
    uint16_t init_raw = AS5600_read_reg16(bus, AS5600_I2C_ADDR, AS5600_REG_ANGLE_H) & 0x0FFFU;
    setup.par.raw_angle    = init_raw;
    setup.par.angle_counts = init_raw;
    setup.par.prev_counts  = init_raw;
    setup.par.total_counts = (int32_t)init_raw;
    setup.par.angle_deg    = ((float)init_raw * 360.0f) / 4096.0f;
    setup.par.total_deg    = setup.par.angle_deg;

    (void)AS5600_magnet_status(&setup.par);
    (void)AS5600_read_agc(&setup.par);
    (void)AS5600_read_magnitude(&setup.par);

    return setup;
}

/*** Procedure & Function Definition ***/
static uint16_t AS5600_read(as5600_par* par)
{
    par->raw_angle    = AS5600_read_reg16(par->twi, par->i2c_addr, AS5600_REG_ANGLE_H) & 0x0FFFU;
    par->angle_counts = (uint16_t)((par->raw_angle - par->zero_offset) & 0x0FFFU);

    // Detect wrap-around across 0 <-> 4095 boundary (half-turn = 2048 counts)
    int16_t delta = (int16_t)par->angle_counts - (int16_t)par->prev_counts;
    if(delta > 2048){
        par->turns--;
    } else if(delta < -2048){
        par->turns++;
    }
    par->prev_counts = par->angle_counts;

    par->total_counts = ((int32_t)par->turns * 4096L) + (int32_t)par->angle_counts;
    par->angle_deg    = ((float)par->angle_counts * 360.0f) / 4096.0f;
    par->total_deg    = ((float)par->total_counts * 360.0f) / 4096.0f;

    return par->angle_counts;
}

static void AS5600_set_zero_here(as5600_par* par)
{
    par->raw_angle    = AS5600_read_reg16(par->twi, par->i2c_addr, AS5600_REG_ANGLE_H) & 0x0FFFU;
    par->zero_offset  = par->raw_angle;
    par->angle_counts = 0U;
    par->prev_counts  = 0U;
    par->turns        = 0;
    par->total_counts = 0L;
    par->angle_deg    = 0.0f;
    par->total_deg    = 0.0f;
}

static void AS5600_reset_turns(as5600_par* par)
{
    par->turns        = 0;
    par->total_counts = (int32_t)par->angle_counts;
    par->total_deg    = par->angle_deg;
}

static uint8_t AS5600_magnet_status(as5600_par* par)
{
    par->status = AS5600_read_reg8(par->twi, par->i2c_addr, AS5600_REG_STATUS);
    return par->status;
}

static uint8_t AS5600_is_magnet_ok(as5600_par* par)
{
    uint8_t st = AS5600_magnet_status(par);
    return ((st & AS5600_STATUS_MD) && !(st & (AS5600_STATUS_ML | AS5600_STATUS_MH))) ? 1U : 0U;
}

static uint8_t AS5600_read_agc(as5600_par* par)
{
    par->agc = AS5600_read_reg8(par->twi, par->i2c_addr, AS5600_REG_AGC);
    return par->agc;
}

static uint16_t AS5600_read_magnitude(as5600_par* par)
{
    par->magnitude = AS5600_read_reg16(par->twi, par->i2c_addr, AS5600_REG_MAGNITUDE_H) & 0x0FFFU;
    return par->magnitude;
}

static void AS5600_set_config(as5600_par* par, uint16_t conf)
{
    par->twi->start();
    par->twi->connect(par->i2c_addr, TWI_WRITE);
    par->twi->master_write(AS5600_REG_CONF_H);
    par->twi->master_write((uint8_t)(conf >> 8));
    par->twi->master_write((uint8_t)(conf & 0xFFU));
    par->twi->stop();
}

/*** EOF ***/

