/**********************************************************************
    MPU9250 (GY-9250 9-Axis Accel + Gyro + AK8963 Magnetometer IMU)
Author:   <sergio.salazar.santos@gmail.com>
License:  GNU General Public License
Hardware: Atmega324A (TWI / I2C)
Date:     10/12/2026
**********************************************************************/
/*** Library ***/
#include "mpu9250.h"

#ifndef M_PI
	#define M_PI 3.14159265358979323846f
#endif

#define AK8963_UT_PER_LSB 0.1499f // 4912.0 uT / 32760 LSB (16-bit mode)

/*** Procedure & Function Declaration ***/
static uint8_t MPU9250_who_am_i(mpu9250_par* par);
static void MPU9250_set_accel_range(mpu9250_par* par, uint8_t range);
static void MPU9250_set_gyro_range(mpu9250_par* par, uint8_t range);
static void MPU9250_calibrate_gyro(mpu9250_par* par, uint16_t samples);
static void MPU9250_set_mag_offsets(mpu9250_par* par, int16_t mx_off, int16_t my_off, int16_t mz_off);
static void MPU9250_set_declination(mpu9250_par* par, float deg);
static void MPU9250_read_all(mpu9250_par* par);

/*** Shared V-Table ***/
static mpu9250_run run_setup = {
    .who_am_i        = MPU9250_who_am_i,
    .set_accel_range = MPU9250_set_accel_range,
    .set_gyro_range  = MPU9250_set_gyro_range,
    .calibrate_gyro  = MPU9250_calibrate_gyro,
    .set_mag_offsets = MPU9250_set_mag_offsets,
    .set_declination = MPU9250_set_declination,
    .read_all        = MPU9250_read_all
};

/*** Internal I2C Helpers ***/
static void I2C_write_reg(TWI_Handler* bus, uint8_t addr, uint8_t reg, uint8_t val)
{
    bus->start();
    bus->connect(addr, TWI_WRITE);
    bus->master_write(reg);
    bus->master_write(val);
    bus->stop();
}

static uint8_t I2C_read_reg(TWI_Handler* bus, uint8_t addr, uint8_t reg)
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

static void AK8963_init(mpu9250_par* par)
{
    uint8_t wia = I2C_read_reg(par->twi, AK8963_I2C_ADDR, AK8963_REG_WIA);
    if(wia != 0x48U){
        par->mag_present = 0U;
        return;
    }
    par->mag_present = 1U;

    // Soft reset AK8963, enter Power-Down, then Fuse ROM access mode (0x0F)
    I2C_write_reg(par->twi, AK8963_I2C_ADDR, AK8963_REG_CNTL2, 0x01U);
    _delay_ms(10);
    I2C_write_reg(par->twi, AK8963_I2C_ADDR, AK8963_REG_CNTL1, 0x00U);
    _delay_ms(5);
    I2C_write_reg(par->twi, AK8963_I2C_ADDR, AK8963_REG_CNTL1, 0x0FU);
    _delay_ms(5);

    // Burst read ASAX, ASAY, ASAZ factory adjustment bytes
    par->twi->start();
    par->twi->connect(AK8963_I2C_ADDR, TWI_WRITE);
    par->twi->master_write(AK8963_REG_ASAX);
    par->twi->start();
    par->twi->connect(AK8963_I2C_ADDR, TWI_READ);
    uint8_t asax = par->twi->master_read(TWI_ACK);
    uint8_t asay = par->twi->master_read(TWI_ACK);
    uint8_t asaz = par->twi->master_read(TWI_NACK);
    par->twi->stop();

    par->mag_asa[0] = (((float)asax - 128.0f) / 256.0f) + 1.0f;
    par->mag_asa[1] = (((float)asay - 128.0f) / 256.0f) + 1.0f;
    par->mag_asa[2] = (((float)asaz - 128.0f) / 256.0f) + 1.0f;

    // Return to Power-Down, then start 16-bit Continuous Measurement Mode 2 (100 Hz = 0x16)
    I2C_write_reg(par->twi, AK8963_I2C_ADDR, AK8963_REG_CNTL1, 0x00U);
    _delay_ms(5);
    I2C_write_reg(par->twi, AK8963_I2C_ADDR, AK8963_REG_CNTL1, 0x16U);
    _delay_ms(10);
}

/*** Constructor ***/
MPU9250_Handle mpu9250_enable(uint8_t i2c_addr, uint8_t accel_range, uint8_t gyro_range)
{
    uint8_t addr = (i2c_addr == MPU9250_I2C_ADDR_HIGH) ? MPU9250_I2C_ADDR_HIGH : MPU9250_I2C_ADDR_LOW;
    TWI_Handler* bus = twi();

    // Reset & wake up MPU9250 with PLL clock source
    I2C_write_reg(bus, addr, MPU9250_REG_PWR_MGMT_1, 0x80U);
    _delay_ms(50);
    I2C_write_reg(bus, addr, MPU9250_REG_PWR_MGMT_1, 0x01U);
    _delay_ms(10);

    // Enable DLPF ~41 Hz (CONFIG = 0x03, ACCEL_CFG2 = 0x03) & 100 Hz sample rate
    I2C_write_reg(bus, addr, MPU9250_REG_CONFIG, 0x03U);
    I2C_write_reg(bus, addr, MPU9250_REG_ACCEL_CFG2, 0x03U);
    I2C_write_reg(bus, addr, MPU9250_REG_SMPLRT_DIV, 9U);

    // Enable I2C Bypass (BYPASS_EN = bit 1) so AK8963 is directly accessible at 0x0C
    I2C_write_reg(bus, addr, MPU9250_REG_INT_PIN_CFG, 0x02U);

    MPU9250_Handle setup = {
        .par = {
            .twi             = bus,
            .i2c_addr        = addr,
            .who_am_i        = I2C_read_reg(bus, addr, MPU9250_REG_WHO_AM_I),
            .mag_present     = 0U,
            .accel_scale     = 16384.0f,
            .gyro_scale      = 131.0f,
            .mag_asa         = {1.0f, 1.0f, 1.0f},
            .gx_bias         = 0,
            .gy_bias         = 0,
            .gz_bias         = 0,
            .mx_bias         = 0,
            .my_bias         = 0,
            .mz_bias         = 0,
            .declination_deg = 0.0f,
            .raw             = {0},
            .data            = {0}
        },
        .run = &run_setup
    };

    MPU9250_set_accel_range(&setup.par, accel_range);
    MPU9250_set_gyro_range(&setup.par, gyro_range);
    AK8963_init(&setup.par);
    MPU9250_read_all(&setup.par);

    return setup;
}

/*** Procedure & Function Definition ***/
static uint8_t MPU9250_who_am_i(mpu9250_par* par)
{
    par->who_am_i = I2C_read_reg(par->twi, par->i2c_addr, MPU9250_REG_WHO_AM_I);
    return par->who_am_i;
}

static void MPU9250_set_accel_range(mpu9250_par* par, uint8_t range)
{
    range &= 0x03U;
    I2C_write_reg(par->twi, par->i2c_addr, MPU9250_REG_ACCEL_CFG, (uint8_t)(range << 3));

    switch(range){
        case MPU9250_ACCEL_4G:  par->accel_scale = 8192.0f;  break;
        case MPU9250_ACCEL_8G:  par->accel_scale = 4096.0f;  break;
        case MPU9250_ACCEL_16G: par->accel_scale = 2048.0f;  break;
        case MPU9250_ACCEL_2G:
        default:                par->accel_scale = 16384.0f; break;
    }
}

static void MPU9250_set_gyro_range(mpu9250_par* par, uint8_t range)
{
    range &= 0x03U;
    I2C_write_reg(par->twi, par->i2c_addr, MPU9250_REG_GYRO_CFG, (uint8_t)(range << 3));

    switch(range){
        case MPU9250_GYRO_500DPS:  par->gyro_scale = 65.5f;  break;
        case MPU9250_GYRO_1000DPS: par->gyro_scale = 32.8f;  break;
        case MPU9250_GYRO_2000DPS: par->gyro_scale = 16.4f;  break;
        case MPU9250_GYRO_250DPS:
        default:                   par->gyro_scale = 131.0f; break;
    }
}

static void MPU9250_read_all(mpu9250_par* par)
{
    uint8_t buf[14];

    // 1. Burst read 14 bytes: Accel (6) + Temp (2) + Gyro (6)
    par->twi->start();
    par->twi->connect(par->i2c_addr, TWI_WRITE);
    par->twi->master_write(MPU9250_REG_ACCEL_XOUT_H);
    par->twi->start();
    par->twi->connect(par->i2c_addr, TWI_READ);
    for(uint8_t i = 0U; i < 13U; i++){
        buf[i] = par->twi->master_read(TWI_ACK);
    }
    buf[13] = par->twi->master_read(TWI_NACK);
    par->twi->stop();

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
    par->data.temp_c = ((float)par->raw.temp_raw / 333.87f) + 21.0f;
    par->data.gx_dps = (float)(par->raw.gx - par->gx_bias) / par->gyro_scale;
    par->data.gy_dps = (float)(par->raw.gy - par->gy_bias) / par->gyro_scale;
    par->data.gz_dps = (float)(par->raw.gz - par->gz_bias) / par->gyro_scale;

    // 2. Read AK8963 Magnetometer if present & DRDY == 1
    if(par->mag_present){
        uint8_t st1 = I2C_read_reg(par->twi, AK8963_I2C_ADDR, AK8963_REG_ST1);
        if(st1 & 0x01U){
            uint8_t mbuf[7];
            par->twi->start();
            par->twi->connect(AK8963_I2C_ADDR, TWI_WRITE);
            par->twi->master_write(AK8963_REG_HXL);
            par->twi->start();
            par->twi->connect(AK8963_I2C_ADDR, TWI_READ);
            for(uint8_t i = 0U; i < 6U; i++){
                mbuf[i] = par->twi->master_read(TWI_ACK);
            }
            mbuf[6] = par->twi->master_read(TWI_NACK); // Reading ST2 unlatches next sample!
            par->twi->stop();

            if(!(mbuf[6] & 0x08U)){ // Check HOFL (magnetic sensor overflow bit)
                par->raw.mx = (int16_t)(((uint16_t)mbuf[1] << 8) | mbuf[0]);
                par->raw.my = (int16_t)(((uint16_t)mbuf[3] << 8) | mbuf[2]);
                par->raw.mz = (int16_t)(((uint16_t)mbuf[5] << 8) | mbuf[4]);

                // Note: AK8963 X/Y axes are swapped relative to MPU9250 Accel/Gyro die
                par->data.mx_ut = (float)(par->raw.my - par->my_bias) * par->mag_asa[1] * AK8963_UT_PER_LSB;
                par->data.my_ut = (float)(par->raw.mx - par->mx_bias) * par->mag_asa[0] * AK8963_UT_PER_LSB;
                par->data.mz_ut = -(float)(par->raw.mz - par->mz_bias) * par->mag_asa[2] * AK8963_UT_PER_LSB;
            }
        }
    }

    // 3. Tilt Pitch, Roll & Tilt-Compensated Compass Heading
    float roll_rad  = atan2f(par->data.ay_g, par->data.az_g);
    float pitch_rad = atan2f(-par->data.ax_g, sqrtf((par->data.ay_g * par->data.ay_g) + (par->data.az_g * par->data.az_g)));

    par->data.roll_deg  = roll_rad  * (180.0f / (float)M_PI);
    par->data.pitch_deg = pitch_rad * (180.0f / (float)M_PI);

    if(par->mag_present){
        float cos_r = cosf(roll_rad),  sin_r = sinf(roll_rad);
        float cos_p = cosf(pitch_rad), sin_p = sinf(pitch_rad);

        float xh = (par->data.mx_ut * cos_p) + (par->data.mz_ut * sin_p);
float yh = (par->data.mx_ut * sin_r * sin_p) + (par->data.my_ut * cos_r) - (par->data.mz_ut * sin_r * cos_p);
float hdg = atan2f(-yh, xh) * (180.0f / (float)M_PI) + par->declination_deg;
if(hdg < 0.0f)    hdg += 360.0f;
if(hdg >= 360.0f) hdg -= 360.0f;
par->data.heading_deg = hdg;
}
}
static void MPU9250_calibrate_gyro(mpu9250_par* par, uint16_t samples)
{
if(samples == 0U) samples = 100U;
int32_t sx = 0, sy = 0, sz = 0;
par->gx_bias = 0;
par->gy_bias = 0;
par->gz_bias = 0;
for(uint16_t i = 0U; i < samples; i++){
MPU9250_read_all(par);
sx += par->raw.gx;
sy += par->raw.gy;
sz += par->raw.gz;
_delay_ms(2);
}
par->gx_bias = (int16_t)(sx / (int32_t)samples);
par->gy_bias = (int16_t)(sy / (int32_t)samples);
par->gz_bias = (int16_t)(sz / (int32_t)samples);
}
static void MPU9250_set_mag_offsets(mpu9250_par* par, int16_t mx_off, int16_t my_off, int16_t mz_off)
{
par->mx_bias = mx_off;
par->my_bias = my_off;
par->mz_bias = mz_off;
}
static void MPU9250_set_declination(mpu9250_par* par, float deg)
{
par->declination_deg = deg;
}
/*** EOF ***/
