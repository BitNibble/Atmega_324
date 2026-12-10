/**********************************************************************
    ADXL345 (GY-291 3-Axis Digital Accelerometer & Tilt I2C Sensor)
Author:   <sergio.salazar.santos@gmail.com>
License:  GNU General Public License
Hardware: Atmega324A (TWI / I2C)
Date:     10/12/2026
**********************************************************************/
/*** Library ***/
#include "adxl345.h"

#ifndef M_PI
	#define M_PI 3.14159265358979323846f
#endif

#define ADXL345_FULL_RES_SCALE 0.00390625f // 1 / 256 g per LSB (~3.9 mg/LSB)

/*** Procedure & Function Declaration ***/
static uint8_t ADXL345_device_id(adxl345_par* par);
static void ADXL345_set_range(adxl345_par* par, uint8_t range);
static void ADXL345_set_odr(adxl345_par* par, uint8_t odr);
static void ADXL345_read(adxl345_par* par);
static void ADXL345_calibrate_flat(adxl345_par* par, uint8_t samples);
static void ADXL345_enable_tap_freefall(adxl345_par* par);
static uint8_t ADXL345_read_int_source(adxl345_par* par);
static void ADXL345_standby(adxl345_par* par);
static void ADXL345_measure(adxl345_par* par);

/*** Shared V-Table ***/
static adxl345_run run_setup = {
    .device_id           = ADXL345_device_id,
    .set_range           = ADXL345_set_range,
    .set_odr             = ADXL345_set_odr,
    .read                = ADXL345_read,
    .calibrate_flat      = ADXL345_calibrate_flat,
    .enable_tap_freefall = ADXL345_enable_tap_freefall,
    .read_int_source     = ADXL345_read_int_source,
    .standby             = ADXL345_standby,
    .measure             = ADXL345_measure
};

/*** Internal I2C Helpers ***/
static void ADXL345_write_reg(TWI_Handler* bus, uint8_t addr, uint8_t reg, uint8_t val)
{
    bus->start();
    bus->connect(addr, TWI_WRITE);
    bus->master_write(reg);
    bus->master_write(val);
    bus->stop();
}

static uint8_t ADXL345_read_reg(TWI_Handler* bus, uint8_t addr, uint8_t reg)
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
ADXL345_Handle adxl345_enable(uint8_t i2c_addr, uint8_t range, uint8_t odr)
{
    uint8_t addr = (i2c_addr == ADXL345_I2C_ADDR_MAIN) ? ADXL345_I2C_ADDR_MAIN : ADXL345_I2C_ADDR_ALT;
    TWI_Handler* bus = twi();

    ADXL345_Handle setup = {
        .par = {
            .twi       = bus,
            .i2c_addr  = addr,
            .dev_id    = 0x00U,
            .range     = (range & 0x03U),
            .raw_x     = 0,
            .raw_y     = 0,
            .raw_z     = 0,
            .ax_g      = 0.0f,
            .ay_g      = 0.0f,
            .az_g      = 0.0f,
            .pitch_deg = 0.0f,
            .roll_deg  = 0.0f
        },
        .run = &run_setup
    };

    setup.par.dev_id = ADXL345_read_reg(bus, addr, ADXL345_REG_DEVID);
    ADXL345_standby(&setup.par);
    ADXL345_set_range(&setup.par, setup.par.range);
    ADXL345_set_odr(&setup.par, odr ? odr : ADXL345_ODR_100HZ);
    ADXL345_measure(&setup.par);
    _delay_ms(10);
    ADXL345_read(&setup.par);

    return setup;
}

/*** Procedure & Function Definition ***/
static uint8_t ADXL345_device_id(adxl345_par* par)
{
    par->dev_id = ADXL345_read_reg(par->twi, par->i2c_addr, ADXL345_REG_DEVID);
    return par->dev_id;
}

static void ADXL345_set_range(adxl345_par* par, uint8_t range)
{
    par->range = (range & 0x03U);
    // Bit 3 (FULL_RES = 1) keeps 3.9 mg/LSB across +-2g, +-4g, +-8g, and +-16g
    ADXL345_write_reg(par->twi, par->i2c_addr, ADXL345_REG_DATA_FORMAT, (uint8_t)((1U << 3) | par->range));
}

static void ADXL345_set_odr(adxl345_par* par, uint8_t odr)
{
    ADXL345_write_reg(par->twi, par->i2c_addr, ADXL345_REG_BW_RATE, (uint8_t)(odr & 0x0FU));
}

static void ADXL345_read(adxl345_par* par)
{
    uint8_t buf[6];

    par->twi->start();
    par->twi->connect(par->i2c_addr, TWI_WRITE);
    par->twi->master_write(ADXL345_REG_DATAX0);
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

    par->ax_g = (float)par->raw_x * ADXL345_FULL_RES_SCALE;
    par->ay_g = (float)par->raw_y * ADXL345_FULL_RES_SCALE;
    par->az_g = (float)par->raw_z * ADXL345_FULL_RES_SCALE;

    // Tilt inclination angles (Pitch and Roll in degrees)
    par->roll_deg  = atan2f(par->ay_g, par->az_g) * (180.0f / (float)M_PI);
    par->pitch_deg = atan2f(-par->ax_g, sqrtf((par->ay_g * par->ay_g) + (par->az_g * par->az_g))) * (180.0f / (float)M_PI);
}

static void ADXL345_calibrate_flat(adxl345_par* par, uint8_t samples)
{
    if(samples == 0U) samples = 32U;

    // Clear existing hardware offsets first
    ADXL345_write_reg(par->twi, par->i2c_addr, ADXL345_REG_OFSX, 0U);
    ADXL345_write_reg(par->twi, par->i2c_addr, ADXL345_REG_OFSY, 0U);
    ADXL345_write_reg(par->twi, par->i2c_addr, ADXL345_REG_OFSZ, 0U);
    _delay_ms(10);

    int32_t sx = 0, sy = 0, sz = 0;
    for(uint8_t i = 0U; i < samples; i++){
        ADXL345_read(par);
        sx += par->raw_x;
        sy += par->raw_y;
        sz += par->raw_z;
        _delay_ms(10);
    }

    int16_t avg_x = (int16_t)(sx / samples);
    int16_t avg_y = (int16_t)(sy / samples);
    int16_t avg_z = (int16_t)(sz / samples) - 256; // Expect +1g (+256 LSB) on Z when flat

    // Hardware offset registers use 15.6 mg/LSB (4x coarser than 3.9 mg/LSB data)
    int8_t trim_x = (int8_t)(-(avg_x / 4));
    int8_t trim_y = (int8_t)(-(avg_y / 4));
    int8_t trim_z = (int8_t)(-(avg_z / 4));

    ADXL345_write_reg(par->twi, par->i2c_addr, ADXL345_REG_OFSX, (uint8_t)trim_x);
    ADXL345_write_reg(par->twi, par->i2c_addr, ADXL345_REG_OFSY, (uint8_t)trim_y);
    ADXL345_write_reg(par->twi, par->i2c_addr, ADXL345_REG_OFSZ, (uint8_t)trim_z);
}

static void ADXL345_enable_tap_freefall(adxl345_par* par)
{
    ADXL345_write_reg(par->twi, par->i2c_addr, ADXL345_REG_THRESH_TAP, 40U);  // 2.5 g tap threshold
    ADXL345_write_reg(par->twi, par->i2c_addr, ADXL345_REG_DUR, 32U);         // 20 ms max tap duration
    ADXL345_write_reg(par->twi, par->i2c_addr, ADXL345_REG_LATENT, 80U);      // 100 ms latency
    ADXL345_write_reg(par->twi, par->i2c_addr, ADXL345_REG_WINDOW, 240U);     // 300 ms double-tap window
    ADXL345_write_reg(par->twi, par->i2c_addr, ADXL345_REG_TAP_AXES, 0x07U);  // Enable X, Y, Z tap

    ADXL345_write_reg(par->twi, par->i2c_addr, ADXL345_REG_THRESH_FF, 7U);    // ~0.44 g free-fall threshold
    ADXL345_write_reg(par->twi, par->i2c_addr, ADXL345_REG_TIME_FF, 20U);     // 100 ms min free-fall time

    ADXL345_write_reg(par->twi, par->i2c_addr, ADXL345_REG_INT_MAP, 0x00U);   // Route all interrupts to INT1
    ADXL345_write_reg(par->twi, par->i2c_addr, ADXL345_REG_INT_ENABLE,
                      (uint8_t)(ADXL345_INT_SINGLE_TAP | ADXL345_INT_DOUBLE_TAP | ADXL345_INT_FREE_FALL));
}

static uint8_t ADXL345_read_int_source(adxl345_par* par)
{
    return ADXL345_read_reg(par->twi, par->i2c_addr, ADXL345_REG_INT_SOURCE);
}

static void ADXL345_standby(adxl345_par* par)
{
    ADXL345_write_reg(par->twi, par->i2c_addr, ADXL345_REG_POWER_CTL, 0x00U);
}

static void ADXL345_measure(adxl345_par* par)
{
    ADXL345_write_reg(par->twi, par->i2c_addr, ADXL345_REG_POWER_CTL, 0x08U);
}

/*** EOF ***/

