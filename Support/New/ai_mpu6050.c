/**********************************************************************
    MPU6050 (6-Axis Accelerometer, Gyroscope & Temp I2C IMU)
Author:   <sergio.salazar.santos@gmail.com>
License:  GNU General Public License
Hardware: Atmega324A (TWI / I2C)
Date:     10/12/2026
**********************************************************************/
/*** Library ***/
#include "mpu6050.h"

/*** Procedure & Function Declaration ***/
static uint8_t MPU6050_who_am_i(mpu6050_par* par);
static void MPU6050_set_accel_range(mpu6050_par* par, uint8_t range);
static void MPU6050_set_gyro_range(mpu6050_par* par, uint8_t range);
static void MPU6050_set_dlpf(mpu6050_par* par, uint8_t dlpf_cfg);
static void MPU6050_set_sample_div(mpu6050_par* par, uint8_t div);
static void MPU6050_calibrate_gyro(mpu6050_par* par, uint16_t samples);
static void MPU6050_read(mpu6050_par* par);
static void MPU6050_sleep(mpu6050_par* par, uint8_t enable);

/*** Shared V-Table ***/
static mpu6050_run run_setup = {
    .who_am_i        = MPU6050_who_am_i,
    .set_accel_range = MPU6050_set_accel_range,
    .set_gyro_range  = MPU6050_set_gyro_range,
    .set_dlpf        = MPU6050_set_dlpf,
    .set_sample_div  = MPU6050_set_sample_div,
    .calibrate_gyro  = MPU6050_calibrate_gyro,
    .read            = MPU6050_read,
    .sleep           = MPU6050_sleep
};

/*** Internal I2C Register Helpers ***/
static void MPU6050_write_reg(uint8_t addr, uint8_t reg, uint8_t val)
{
    twi()->start();
    twi()->connect(addr, TWI_WRITE);
    twi()->master_write(reg);
    twi()->master_write(val);
    twi()->stop();
}

static uint8_t MPU6050_read_reg(uint8_t addr, uint8_t reg)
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
MPU6050_Handle mpu6050_enable(uint8_t i2c_addr, uint8_t accel_range, uint8_t gyro_range)
{
    uint8_t addr = (i2c_addr == MPU6050_I2C_ADDR_HIGH) ? MPU6050_I2C_ADDR_HIGH : MPU6050_I2C_ADDR_LOW;

    // Wake up device & select PLL with X-axis gyro reference (CLKSEL = 1)
    MPU6050_write_reg(addr, MPU6050_REG_PWR_MGMT_1, 0x01U);
    _delay_ms(10);

    // Enable I2C AUX bypass so external magnetometers on GY-87 are accessible directly
    MPU6050_write_reg(addr, MPU6050_REG_INT_PIN_CFG, 0x02U);

    MPU6050_Handle setup = {
        .par = {
            .i2c_addr    = addr,
            .who_am_i    = 0x00U,
            .accel_scale = 16384.0f,
            .gyro_scale  = 131.0f,
            .gx_bias     = 0,
            .gy_bias     = 0,
            .gz_bias     = 0,
            .raw         = {0},
            .data        = {0}
        },
        .run = &run_setup
    };

    setup.par.who_am_i = MPU6050_read_reg(addr, MPU6050_REG_WHO_AM_I);
    MPU6050_set_dlpf(&setup.par, MPU6050_DLPF_44HZ);
    MPU6050_set_sample_div(&setup.par, 9U); // 1 kHz / (1 + 9) = 100 Hz sample rate
    MPU6050_set_accel_range(&setup.par, accel_range);
    MPU6050_set_gyro_range(&setup.par, gyro_range);

    return setup;
}

/*** Procedure & Function Definition ***/
static uint8_t MPU6050_who_am_i(mpu6050_par* par)
{
    par->who_am_i = MPU6050_read_reg(par->i2c_addr, MPU6050_REG_WHO_AM_I);
    return par->who_am_i;
}

static void MPU6050_set_accel_range(mpu6050_par* par, uint8_t range)
{
    range &= 0x03U;
    MPU6050_write_reg(par->i2c_addr, MPU6050_REG_ACCEL_CFG, (uint8_t)(range << 3));

    switch(range){
        case MPU6050_ACCEL_4G:  par->accel_scale = 8192.0f;  break;
        case MPU6050_ACCEL_8G:  par->accel_scale = 4096.0f;  break;
        case MPU6050_ACCEL_16G: par->accel_scale = 2048.0f;  break;
        case MPU6050_ACCEL_2G:
        default:                par->accel_scale = 16384.0f; break;
    }
}

static void MPU6050_set_gyro_range(mpu6050_par* par, uint8_t range)
{
    range &= 0x03U;
    MPU6050_write_reg(par->i2c_addr, MPU6050_REG_GYRO_CFG, (uint8_t)(range << 3));

    switch(range){
        case MPU6050_GYRO_500DPS:  par->gyro_scale = 65.5f;  break;
        case MPU6050_GYRO_1000DPS: par->gyro_scale = 32.8f;  break;
        case MPU6050_GYRO_2000DPS: par->gyro_scale = 16.4f;  break;
        case MPU6050_GYRO_250DPS:
        default:                   par->gyro_scale = 131.0f; break;
    }
}

static void MPU6050_set_dlpf(mpu6050_par* par, uint8_t dlpf_cfg)
{
    MPU6050_write_reg(par->i2c_addr, MPU6050_REG_CONFIG, (uint8_t)(dlpf_cfg & 0x07U));
}

static void MPU6050_set_sample_div(mpu6050_par* par, uint8_t div)
{
    MPU6050_write_reg(par->i2c_addr, MPU6050_REG_SMPLRT_DIV, div);
}

static void MPU6050_read(mpu6050_par* par)
{
    uint8_t buf[14];

    twi()->start();
    twi()->connect(par->i2c_addr, TWI_WRITE);
    twi()->master_write(MPU6050_REG_ACCEL_XOUT);
    twi()->start();
    twi()->connect(par->i2c_addr, TWI_READ);

    for(uint8_t i = 0U; i < 13U; i++){
        buf[i] = twi()->master_read(TWI_ACK);
    }
    buf[13] = twi()->master_read(TWI_NACK);
    twi()->stop();

    par->raw.ax       = (int16_t)(((uint16_t)buf[0]  << 8) | buf[1]);
    par->raw.ay       = (int16_t)(((uint16_t)buf[2]  << 8) | buf[3]);
    par->raw.az       = (int16_t)(((uint16_t)buf[4]  << 8) | buf[5]);
    par->raw.temp_raw = (int16_t)(((uint16_t)buf[6]  << 8) | buf[7]);
    par->raw.gx       = (int16_t)(((uint16_t)buf[8]  << 8) | buf[9]);
    par->raw.gy       = (int16_t)(((uint16_t)buf[10] << 8) | buf[11]);
    par->raw.gz       = (int16_t)(((uint16_t)buf[12] << 8) | buf[13]);

    par->data.ax_g   = (float)par->raw.ax / par->accel_scale;
    par->data.ay_g   = (float)par->raw.ay / par->accel_scale;
    par->data.az_g   = (float)par->raw.az / par->accel_scale;

    par->data.temp_c = ((float)par->raw.temp_raw / 340.0f) + 36.53f;

    par->data.gx_dps = (float)(par->raw.gx - par->gx_bias) / par->gyro_scale;
    par->data.gy_dps = (float)(par->raw.gy - par->gy_bias) / par->gyro_scale;
    par->data.gz_dps = (float)(par->raw.gz - par->gz_bias) / par->gyro_scale;
}

static void MPU6050_calibrate_gyro(mpu6050_par* par, uint16_t samples)
{
    if(samples == 0U) samples = 100U;
    int32_t sx = 0, sy = 0, sz = 0;

    par->gx_bias = 0;
    par->gy_bias = 0;
    par->gz_bias = 0;

    for(uint16_t i = 0U; i < samples; i++){
        MPU6050_read(par);
        sx += par->raw.gx;
        sy += par->raw.gy;
        sz += par->raw.gz;
        _delay_ms(2);
    }

    par->gx_bias = (int16_t)(sx / (int32_t)samples);
    par->gy_bias = (int16_t)(sy / (int32_t)samples);
    par->gz_bias = (int16_t)(sz / (int32_t)samples);
}

static void MPU6050_sleep(mpu6050_par* par, uint8_t enable)
{
    uint8_t pwr = MPU6050_read_reg(par->i2c_addr, MPU6050_REG_PWR_MGMT_1);
    if(enable) pwr |=  (1U << 6);
    else       pwr &= ~(1U << 6);
    MPU6050_write_reg(par->i2c_addr, MPU6050_REG_PWR_MGMT_1, pwr);
}

/*** EOF ***/

