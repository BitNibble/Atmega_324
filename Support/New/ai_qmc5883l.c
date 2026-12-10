/**********************************************************************
    QMC5883L (GY-271 3-Axis Digital Magnetometer & Compass I2C Sensor)
Author:   <sergio.salazar.santos@gmail.com>
License:  GNU General Public License
Hardware: Atmega324A (TWI / I2C)
Date:     10/12/2026
**********************************************************************/
/*** Library ***/
#include "qmc5883l.h"

#ifndef M_PI
	#define M_PI 3.14159265358979323846f
#endif

/*** Procedure & Function Declaration ***/
static uint8_t QMC5883L_chip_id(qmc5883l_par* par);
static uint8_t QMC5883L_data_ready(qmc5883l_par* par);
static uint8_t QMC5883L_read(qmc5883l_par* par);
static void QMC5883L_set_config(qmc5883l_par* par, uint8_t odr, uint8_t rng, uint8_t osr);
static void QMC5883L_set_offsets(qmc5883l_par* par, int16_t ox, int16_t oy, int16_t oz);
static void QMC5883L_set_declination(qmc5883l_par* par, float deg);
static void QMC5883L_standby(qmc5883l_par* par);
static void QMC5883L_continuous(qmc5883l_par* par);
static void QMC5883L_soft_reset(qmc5883l_par* par);

/*** Shared V-Table ***/
static qmc5883l_run run_setup = {
    .chip_id         = QMC5883L_chip_id,
    .data_ready      = QMC5883L_data_ready,
    .read            = QMC5883L_read,
    .set_config      = QMC5883L_set_config,
    .set_offsets     = QMC5883L_set_offsets,
    .set_declination = QMC5883L_set_declination,
    .standby         = QMC5883L_standby,
    .continuous      = QMC5883L_continuous,
    .soft_reset      = QMC5883L_soft_reset
};

/*** Internal I2C Helpers ***/
static void QMC5883L_write_reg(TWI_Handler* bus, uint8_t addr, uint8_t reg, uint8_t val)
{
    bus->start();
    bus->connect(addr, TWI_WRITE);
    bus->master_write(reg);
    bus->master_write(val);
    bus->stop();
}

static uint8_t QMC5883L_read_reg(TWI_Handler* bus, uint8_t addr, uint8_t reg)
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
QMC5883L_Handle qmc5883l_enable(uint8_t odr, uint8_t rng, uint8_t osr)
{
    TWI_Handler* bus = twi();

    QMC5883L_Handle setup = {
        .par = {
            .twi             = bus,
            .i2c_addr        = QMC5883L_I2C_ADDR,
            .chip_id         = 0x00U,
            .ctrl1           = 0x00U,
            .lsb_per_gauss   = 12000.0f,
            .raw_x           = 0,
            .raw_y           = 0,
            .raw_z           = 0,
            .off_x           = 0,
            .off_y           = 0,
            .off_z           = 0,
            .mx_g            = 0.0f,
            .my_g            = 0.0f,
            .mz_g            = 0.0f,
            .declination_deg = 0.0f,
            .heading_deg     = 0.0f,
            .overflow        = 0U
        },
        .run = &run_setup
    };

    QMC5883L_soft_reset(&setup.par);
    setup.par.chip_id = QMC5883L_read_reg(bus, QMC5883L_I2C_ADDR, QMC5883L_REG_CHIP_ID);
    QMC5883L_set_config(&setup.par, odr, rng, osr);

    return setup;
}

/*** Procedure & Function Definition ***/
static uint8_t QMC5883L_chip_id(qmc5883l_par* par)
{
    par->chip_id = QMC5883L_read_reg(par->twi, par->i2c_addr, QMC5883L_REG_CHIP_ID);
    return par->chip_id;
}

static uint8_t QMC5883L_data_ready(qmc5883l_par* par)
{
    uint8_t st = QMC5883L_read_reg(par->twi, par->i2c_addr, QMC5883L_REG_STATUS);
    par->overflow = (st & (1U << 1)) ? 1U : 0U;
    return (st & (1U << 0)) ? 1U : 0U;
}

static uint8_t QMC5883L_read(qmc5883l_par* par)
{
    uint8_t buf[6];

    par->twi->start();
    par->twi->connect(par->i2c_addr, TWI_WRITE);
    par->twi->master_write(QMC5883L_REG_XOUT_L);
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

    par->mx_g = (float)cx / par->lsb_per_gauss;
    par->my_g = (float)cy / par->lsb_per_gauss;
    par->mz_g = (float)cz / par->lsb_per_gauss;

    // Compute 2D compass heading in degrees (0.0 .. 359.9)
    float heading = atan2f((float)cy, (float)cx) * (180.0f / (float)M_PI);
    heading += par->declination_deg;
    if(heading < 0.0f)    heading += 360.0f;
    if(heading >= 360.0f) heading -= 360.0f;
    par->heading_deg = heading;

    return 1U;
}

static void QMC5883L_set_config(qmc5883l_par* par, uint8_t odr, uint8_t rng, uint8_t osr)
{
    uint8_t rng_bits = (rng == QMC5883L_RNG_8G) ? QMC5883L_RNG_8G : QMC5883L_RNG_2G;
    par->lsb_per_gauss = (rng_bits == QMC5883L_RNG_8G) ? 3000.0f : 12000.0f;

    par->ctrl1 = (uint8_t)((osr & 0xC0U) | rng_bits | (odr & 0x0CU) | QMC5883L_MODE_CONTINUOUS);

    // Enable auto pointer rollover (ROL_PNT = bit 6 of CTRL2)
    QMC5883L_write_reg(par->twi, par->i2c_addr, QMC5883L_REG_CTRL2, 0x40U);
    QMC5883L_write_reg(par->twi, par->i2c_addr, QMC5883L_REG_SET_RESET, 0x01U);
    QMC5883L_write_reg(par->twi, par->i2c_addr, QMC5883L_REG_CTRL1, par->ctrl1);
}

static void QMC5883L_set_offsets(qmc5883l_par* par, int16_t ox, int16_t oy, int16_t oz)
{
    par->off_x = ox;
    par->off_y = oy;
    par->off_z = oz;
}

static void QMC5883L_set_declination(qmc5883l_par* par, float deg)
{
    par->declination_deg = deg;
}

static void QMC5883L_standby(qmc5883l_par* par)
{
    par->ctrl1 &= (uint8_t)~0x03U;
    QMC5883L_write_reg(par->twi, par->i2c_addr, QMC5883L_REG_CTRL1, par->ctrl1);
}

static void QMC5883L_continuous(qmc5883l_par* par)
{
    par->ctrl1 = (uint8_t)((par->ctrl1 & ~0x03U) | QMC5883L_MODE_CONTINUOUS);
    QMC5883L_write_reg(par->twi, par->i2c_addr, QMC5883L_REG_CTRL1, par->ctrl1);
}

static void QMC5883L_soft_reset(qmc5883l_par* par)
{
    QMC5883L_write_reg(par->twi, par->i2c_addr, QMC5883L_REG_CTRL2, 0x80U);
    _delay_ms(5);
    QMC5883L_write_reg(par->twi, par->i2c_addr, QMC5883L_REG_SET_RESET, 0x01U);
}

/*** EOF ***/

