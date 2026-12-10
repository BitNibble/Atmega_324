/**********************************************************************
    HSCDTD008A (Alps 3-Axis Geomagnetic Compass I2C Sensor)
Author:   <sergio.salazar.santos@gmail.com>
License:  GNU General Public License
Hardware: Atmega324A (TWI / I2C)
Date:     10/12/2026
**********************************************************************/
/*** Library ***/
#include "hscdtd008a.h"

#ifndef M_PI
	#define M_PI 3.14159265358979323846f
#endif

#define HSCDTD008A_UT_PER_LSB 0.15f // 2400 uT / 16000 LSB (15-bit mode)

/*** Procedure & Function Declaration ***/
static uint8_t HSCDTD008A_who_am_i(hscdtd008a_par* par);
static void HSCDTD008A_set_odr(hscdtd008a_par* par, uint8_t odr_bits);
static uint8_t HSCDTD008A_data_ready(hscdtd008a_par* par);
static void HSCDTD008A_read(hscdtd008a_par* par);
static void HSCDTD008A_force_measure(hscdtd008a_par* par);
static void HSCDTD008A_set_offsets(hscdtd008a_par* par, int16_t ox, int16_t oy, int16_t oz);
static void HSCDTD008A_set_declination(hscdtd008a_par* par, float deg);
static void HSCDTD008A_standby(hscdtd008a_par* par);
static void HSCDTD008A_active(hscdtd008a_par* par);
static void HSCDTD008A_soft_reset(hscdtd008a_par* par);

/*** Shared V-Table ***/
static hscdtd008a_run run_setup = {
    .who_am_i        = HSCDTD008A_who_am_i,
    .set_odr         = HSCDTD008A_set_odr,
    .data_ready      = HSCDTD008A_data_ready,
    .read            = HSCDTD008A_read,
    .force_measure   = HSCDTD008A_force_measure,
    .set_offsets     = HSCDTD008A_set_offsets,
    .set_declination = HSCDTD008A_set_declination,
    .standby         = HSCDTD008A_standby,
    .active          = HSCDTD008A_active,
    .soft_reset      = HSCDTD008A_soft_reset
};

/*** Internal I2C Helpers ***/
static void HSCDTD008A_write_reg(TWI_Handler* bus, uint8_t addr, uint8_t reg, uint8_t val)
{
    bus->start();
    bus->connect(addr, TWI_WRITE);
    bus->master_write(reg);
    bus->master_write(val);
    bus->stop();
}

static uint8_t HSCDTD008A_read_reg(TWI_Handler* bus, uint8_t addr, uint8_t reg)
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
HSCDTD008A_Handle hscdtd008a_enable(uint8_t odr_bits)
{
    TWI_Handler* bus = twi();

    HSCDTD008A_Handle setup = {
        .par = {
            .twi             = bus,
            .i2c_addr        = HSCDTD008A_I2C_ADDR,
            .who_am_i        = 0x00U,
            .ctrl1           = (uint8_t)(0x80U | (odr_bits & 0x18U)), // PC=1 (Active), FS=0 (Normal)
            .raw_x           = 0,
            .raw_y           = 0,
            .raw_z           = 0,
            .off_x           = 0,
            .off_y           = 0,
            .off_z           = 0,
            .mx_ut           = 0.0f,
            .my_ut           = 0.0f,
            .mz_ut           = 0.0f,
            .mx_g            = 0.0f,
            .my_g            = 0.0f,
            .mz_g            = 0.0f,
            .declination_deg = 0.0f,
            .heading_deg     = 0.0f,
            .temp_c          = 25
        },
        .run = &run_setup
    };

    HSCDTD008A_soft_reset(&setup.par);
    setup.par.who_am_i = HSCDTD008A_read_reg(bus, HSCDTD008A_I2C_ADDR, HSCDTD008A_REG_WHO_AM_I);

    // Select 15-bit resolution (RS = bit 4 of CTRL4 = 0x90)
    HSCDTD008A_write_reg(bus, HSCDTD008A_I2C_ADDR, HSCDTD008A_REG_CTRL4, 0x90U);
    HSCDTD008A_write_reg(bus, HSCDTD008A_I2C_ADDR, HSCDTD008A_REG_CTRL1, setup.par.ctrl1);

    // Trigger initial temperature & offset compensation (TCS=1, OCL=1 in CTRL3)
    HSCDTD008A_write_reg(bus, HSCDTD008A_I2C_ADDR, HSCDTD008A_REG_CTRL3, 0x03U);
    _delay_ms(15);
    HSCDTD008A_read(&setup.par);

    return setup;
}

/*** Procedure & Function Definition ***/
static uint8_t HSCDTD008A_who_am_i(hscdtd008a_par* par)
{
    par->who_am_i = HSCDTD008A_read_reg(par->twi, par->i2c_addr, HSCDTD008A_REG_WHO_AM_I);
    return par->who_am_i;
}

static void HSCDTD008A_set_odr(hscdtd008a_par* par, uint8_t odr_bits)
{
    par->ctrl1 = (uint8_t)((par->ctrl1 & ~0x18U) | (odr_bits & 0x18U));
    HSCDTD008A_write_reg(par->twi, par->i2c_addr, HSCDTD008A_REG_CTRL1, par->ctrl1);
}

static uint8_t HSCDTD008A_data_ready(hscdtd008a_par* par)
{
    uint8_t st = HSCDTD008A_read_reg(par->twi, par->i2c_addr, HSCDTD008A_REG_STATUS);
    return (st & (1U << 6)) ? 1U : 0U; // DRDY = bit 6
}

static void HSCDTD008A_read(hscdtd008a_par* par)
{
    uint8_t buf[6];

    par->twi->start();
    par->twi->connect(par->i2c_addr, TWI_WRITE);
    par->twi->master_write(HSCDTD008A_REG_OUT_X_L);
    par->twi->start();
    par->twi->connect(par->i2c_addr, TWI_READ);

    for(uint8_t i = 0U; i < 5U; i++){
        buf[i] = par->twi->master_read(TWI_ACK);
    }
    buf[5] = par->twi->master_read(TWI_NACK);
    par->twi->stop();

    par->raw_x = (int16_t)(((uint16_t)buf[1] << 8) | buf[0]);
    par->raw_y = (int16_t)(((uint16_t)buf[3] << 8) | buf[2]);
    par->raw_z = (int16_t)(((uint16_t)buf[5] << 8) | buf[4]);

    int16_t cx = par->raw_x - par->off_x;
    int16_t cy = par->raw_y - par->off_y;
    int16_t cz = par->raw_z - par->off_z;

    par->mx_ut = (float)cx * HSCDTD008A_UT_PER_LSB;
    par->my_ut = (float)cy * HSCDTD008A_UT_PER_LSB;
    par->mz_ut = (float)cz * HSCDTD008A_UT_PER_LSB;

    par->mx_g = par->mx_ut * 0.01f;
    par->my_g = par->my_ut * 0.01f;
    par->mz_g = par->mz_ut * 0.01f;

    float hdg = atan2f(par->my_ut, par->mx_ut) * (180.0f / (float)M_PI) + par->declination_deg;
    if(hdg < 0.0f)    hdg += 360.0f;
    if(hdg >= 360.0f) hdg -= 360.0f;
    par->heading_deg = hdg;

    par->temp_c = (int8_t)HSCDTD008A_read_reg(par->twi, par->i2c_addr, HSCDTD008A_REG_TEMP);
}

static void HSCDTD008A_force_measure(hscdtd008a_par* par)
{
    // Set PC=1 and FS=1 (Force State) in CTRL1, then trigger FRC (bit 6 of CTRL3)
    uint8_t force_ctrl1 = (uint8_t)(0x82U | (par->ctrl1 & 0x18U));
    HSCDTD008A_write_reg(par->twi, par->i2c_addr, HSCDTD008A_REG_CTRL1, force_ctrl1);
    HSCDTD008A_write_reg(par->twi, par->i2c_addr, HSCDTD008A_REG_CTRL3, 0x40U);
    _delay_ms(10);
    HSCDTD008A_read(par);
}

static void HSCDTD008A_set_offsets(hscdtd008a_par* par, int16_t ox, int16_t oy, int16_t oz)
{
    par->off_x = ox;
    par->off_y = oy;
    par->off_z = oz;
}

static void HSCDTD008A_set_declination(hscdtd008a_par* par, float deg)
{
    par->declination_deg = deg;
}

static void HSCDTD008A_standby(hscdtd008a_par* par)
{
    par->ctrl1 &= (uint8_t)~0x80U; // Clear PC bit
    HSCDTD008A_write_reg(par->twi, par->i2c_addr, HSCDTD008A_REG_CTRL1, par->ctrl1);
}

static void HSCDTD008A_active(hscdtd008a_par* par)
{
    par->ctrl1 |= 0x80U; // Set PC bit
    HSCDTD008A_write_reg(par->twi, par->i2c_addr, HSCDTD008A_REG_CTRL1, par->ctrl1);
}

static void HSCDTD008A_soft_reset(hscdtd008a_par* par)
{
    HSCDTD008A_write_reg(par->twi, par->i2c_addr, HSCDTD008A_REG_CTRL3, 0x80U);
    _delay_ms(10);
}

/*** EOF ***/
