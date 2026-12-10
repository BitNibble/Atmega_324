/**********************************************************************
    LSM6DSO (6-Axis Accelerometer, Gyroscope & Inclination I2C IMU)
Author:   <sergio.salazar.santos@gmail.com>
License:  GNU General Public License
Hardware: Atmega324A (TWI / I2C)
Date:     10/12/2026
**********************************************************************/
/*** Library ***/
#include "lsm6dso.h"

#ifndef M_PI
	#define M_PI 3.14159265358979323846f
#endif

/*** Procedure & Function Declaration ***/
static uint8_t LSM6DSO_who_am_i(lsm6dso_par* par);
static void LSM6DSO_set_accel_config(lsm6dso_par* par, uint8_t odr, uint8_t fs);
static void LSM6DSO_set_gyro_config(lsm6dso_par* par, uint8_t odr, uint8_t fs);
static void LSM6DSO_calibrate_gyro(lsm6dso_par* par, uint16_t samples);
static uint8_t LSM6DSO_data_ready(lsm6dso_par* par);
static void LSM6DSO_read(lsm6dso_par* par);
static void LSM6DSO_soft_reset(lsm6dso_par* par);

/*** Shared V-Table ***/
static lsm6dso_run run_setup = {
    .who_am_i         = LSM6DSO_who_am_i,
    .set_accel_config = LSM6DSO_set_accel_config,
    .set_gyro_config  = LSM6DSO_set_gyro_config,
    .calibrate_gyro   = LSM6DSO_calibrate_gyro,
    .data_ready       = LSM6DSO_data_ready,
    .read             = LSM6DSO_read,
    .soft_reset       = LSM6DSO_soft_reset
};

/*** Internal I2C Helpers ***/
static void LSM6DSO_write_reg(TWI_Handler* bus, uint8_t addr, uint8_t reg, uint8_t val)
{
    bus->start();
    bus->connect(addr, TWI_WRITE);
    bus->master_write(reg);
    bus->master_write(val);
    bus->stop();
}

static uint8_t LSM6DSO_read_reg(TWI_Handler* bus, uint8_t addr, uint8_t reg)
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
LSM6DSO_Handle lsm6dso_enable(uint8_t i2c_addr, uint8_t accel_fs, uint8_t gyro_fs)
{
    uint8_t addr = (i2c_addr == LSM6DSO_I2C_ADDR_HIGH) ? LSM6DSO_I2C_ADDR_HIGH : LSM6DSO_I2C_ADDR_LOW;
    TWI_Handler* bus = twi();

    LSM6DSO_Handle setup = {
        .par = {
            .twi              = bus,
            .i2c_addr         = addr,
            .who_am_i         = 0x00U,
            .accel_odr        = LSM6DSO_ODR_104HZ,
            .accel_fs         = accel_fs,
            .gyro_odr         = LSM6DSO_ODR_104HZ,
            .gyro_fs          = gyro_fs,
            .accel_g_per_lsb  = 0.000061f,
            .gyro_dps_per_lsb = 0.00875f,
            .gx_bias          = 0,
            .gy_bias          = 0,
            .gz_bias          = 0,
            .raw              = {0},
            .data             = {0}
        },
        .run = &run_setup
    };

    LSM6DSO_soft_reset(&setup.par);
    setup.par.who_am_i = LSM6DSO_read_reg(bus, addr, LSM6DSO_REG_WHO_AM_I);

    // Enable Block Data Update (BDU = bit 6) & Auto-Increment (IF_INC = bit 2)
    LSM6DSO_write_reg(bus, addr, LSM6DSO_REG_CTRL3_C, 0x44U);

    LSM6DSO_set_accel_config(&setup.par, LSM6DSO_ODR_104HZ, accel_fs);
    LSM6DSO_set_gyro_config(&setup.par, LSM6DSO_ODR_104HZ, gyro_fs);
    _delay_ms(15);
    LSM6DSO_read(&setup.par);

    return setup;
}

/*** Procedure & Function Definition ***/
static uint8_t LSM6DSO_who_am_i(lsm6dso_par* par)
{
    par->who_am_i = LSM6DSO_read_reg(par->twi, par->i2c_addr, LSM6DSO_REG_WHO_AM_I);
    return par->who_am_i;
}

static void LSM6DSO_set_accel_config(lsm6dso_par* par, uint8_t odr, uint8_t fs)
{
    par->accel_odr = (odr & 0xF0U);
    par->accel_fs  = (fs  & 0x0CU);

    switch(par->accel_fs){
        case LSM6DSO_ACCEL_4G:  par->accel_g_per_lsb = 0.000122f; break;
        case LSM6DSO_ACCEL_8G:  par->accel_g_per_lsb = 0.000244f; break;
        case LSM6DSO_ACCEL_16G: par->accel_g_per_lsb = 0.000488f; break;
        case LSM6DSO_ACCEL_2G:
        default:                par->accel_g_per_lsb = 0.000061f; break;
    }

    LSM6DSO_write_reg(par->twi, par->i2c_addr, LSM6DSO_REG_CTRL1_XL, (uint8_t)(par->accel_odr | par->accel_fs));
}

static void LSM6DSO_set_gyro_config(lsm6dso_par* par, uint8_t odr, uint8_t fs)
{
    par->gyro_odr = (odr & 0xF0U);
    par->gyro_fs  = (fs  & 0x0EU);

    switch(par->gyro_fs){
        case LSM6DSO_GYRO_125DPS:  par->gyro_dps_per_lsb = 0.004375f; break;
        case LSM6DSO_GYRO_500DPS:  par->gyro_dps_per_lsb = 0.017500f; break;
        case LSM6DSO_GYRO_1000DPS: par->gyro_dps_per_lsb = 0.035000f; break;
        case LSM6DSO_GYRO_2000DPS: par->gyro_dps_per_lsb = 0.070000f; break;
        case LSM6DSO_GYRO_250DPS:
        default:                   par->gyro_dps_per_lsb = 0.008750f; break;
    }

    LSM6DSO_write_reg(par->twi, par->i2c_addr, LSM6DSO_REG_CTRL2_G, (uint8_t)(par->gyro_odr | par->gyro_fs));
}

static uint8_t LSM6DSO_data_ready(lsm6dso_par* par)
{
    uint8_t st = LSM6DSO_read_reg(par->twi, par->i2c_addr, LSM6DSO_REG_STATUS);
    return ((st & 0x03U) == 0x03U) ? 1U : 0U; // Both XLDA and GDA ready
}

static void LSM6DSO_read(lsm6dso_par* par)
{
    uint8_t buf[14];

    // Burst read 14 bytes: Temp (2) + Gyro (6) + Accel (6)
    par->twi->start();
    par->twi->connect(par->i2c_addr, TWI_WRITE);
    par->twi->master_write(LSM6DSO_REG_OUT_TEMP_L);
    par->twi->start();
    par->twi->connect(par->i2c_addr, TWI_READ);
    for(uint8_t i = 0U; i < 13U; i++){
        buf[i] = par->twi->master_read(TWI_ACK);
    }
    buf[13] = par->twi->master_read(TWI_NACK);
    par->twi->stop();

    par->raw.temp_raw = (int16_t)(((uint16_t)buf[1]  << 8) | buf[0]);
    par->raw.gx       = (int16_t)(((uint16_t)buf[3]  << 8) | buf[2]);
    par->raw.gy       = (int16_t)(((uint16_t)buf[5]  << 8) | buf[4]);
    par->raw.gz       = (int16_t)(((uint16_t)buf[7]  << 8) | buf[6]);
    par->raw.ax       = (int16_t)(((uint16_t)buf[9]  << 8) | buf[8]);
    par->raw.ay       = (int16_t)(((uint16_t)buf[11] << 8) | buf[10]);
    par->raw.az       = (int16_t)(((uint16_t)buf[13] << 8) | buf[12]);

    par->data.temp_c = 25.0f + ((float)par->raw.temp_raw / 256.0f);

    par->data.gx_dps = (float)(par->raw.gx - par->gx_bias) * par->gyro_dps_per_lsb;
    par->data.gy_dps = (float)(par->raw.gy - par->gy_bias) * par->gyro_dps_per_lsb;
    par->data.gz_dps = (float)(par->raw.gz - par->gz_bias) * par->gyro_dps_per_lsb;

    par->data.ax_g   = (float)par->raw.ax * par->accel_g_per_lsb;
    par->data.ay_g   = (float)par->raw.ay * par->accel_g_per_lsb;
    par->data.az_g   = (float)par->raw.az * par->accel_g_per_lsb;

    par->data.roll_deg  = atan2f(par->data.ay_g, par->data.az_g) * (180.0f / (float)M_PI);
    par->data.pitch_deg = atan2f(-par->data.ax_g, sqrtf((par->data.ay_g * par->data.ay_g) + (par->data.az_g * par->data.az_g))) * (180.0f / (float)M_PI);
}

static void LSM6DSO_calibrate_gyro(lsm6dso_par* par, uint16_t samples)
{
    if(samples == 0U) samples = 100U;
    int32_t sx = 0, sy = 0, sz = 0;

    par->gx_bias = 0;
    par->gy_bias = 0;
    par->gz_bias = 0;

    for(uint16_t i = 0U; i < samples; i++){
        LSM6DSO_read(par);
        sx += par->raw.gx;
        sy += par->raw.gy;
        sz += par->raw.gz;
        _delay_ms(5);
    }

    par->gx_bias = (int16_t)(sx / (int32_t)samples);
    par->gy_bias = (int16_t)(sy / (int32_t)samples);
    par->gz_bias = (int16_t)(sz / (int32_t)samples);
}

static void LSM6DSO_soft_reset(lsm6dso_par* par)
{
    LSM6DSO_write_reg(par->twi, par->i2c_addr, LSM6DSO_REG_CTRL3_C, 0x01U);
    _delay_ms(10);
}

/*** EOF ***/

