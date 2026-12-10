/**********************************************************************
    MPU9250 (GY-9250 9-Axis Accel + Gyro + AK8963 Magnetometer IMU)
Author:   <sergio.salazar.santos@gmail.com>
License:  GNU General Public License
Hardware: Atmega324A (TWI / I2C)
Date:     10/12/2026
**********************************************************************/
#ifndef _MPU9250_H_
	#define _MPU9250_H_

/*** Library ***/
#include "atmega324a.h"
#include "atmega324a_twi.h"
#include <math.h>

/*** Constant & Macro ***/
#define MPU9250_I2C_ADDR_LOW      0x68 // AD0 = LOW (Default)
#define MPU9250_I2C_ADDR_HIGH     0x69 // AD0 = HIGH
#define AK8963_I2C_ADDR           0x0C // Internal Magnetometer 7-bit I2C Address

// MPU9250 Registers
#define MPU9250_REG_SMPLRT_DIV    0x19
#define MPU9250_REG_CONFIG        0x1A
#define MPU9250_REG_GYRO_CFG      0x1B
#define MPU9250_REG_ACCEL_CFG     0x1C
#define MPU9250_REG_ACCEL_CFG2    0x1D
#define MPU9250_REG_INT_PIN_CFG   0x37
#define MPU9250_REG_ACCEL_XOUT_H  0x3B // 14-byte burst (Accel + Temp + Gyro)
#define MPU9250_REG_PWR_MGMT_1    0x6B
#define MPU9250_REG_WHO_AM_I      0x75 // 0x71 (MPU9250) or 0x70 (MPU6500)

// AK8963 Magnetometer Registers
#define AK8963_REG_WIA            0x00 // Device ID = 0x48
#define AK8963_REG_ST1            0x02 // Data Ready (bit 0)
#define AK8963_REG_HXL            0x03 // 6-byte mag burst + ST2 (7 bytes total)
#define AK8963_REG_CNTL1          0x0A // Mode & 16-bit resolution
#define AK8963_REG_CNTL2          0x0B // Soft reset (0x01)
#define AK8963_REG_ASAX           0x10 // Factory X/Y/Z sensitivity adjustment (Fuse ROM)

// Full-Scale Ranges
#define MPU9250_ACCEL_2G          0U
#define MPU9250_ACCEL_4G          1U
#define MPU9250_ACCEL_8G          2U
#define MPU9250_ACCEL_16G         3U

#define MPU9250_GYRO_250DPS       0U
#define MPU9250_GYRO_500DPS       1U
#define MPU9250_GYRO_1000DPS      2U
#define MPU9250_GYRO_2000DPS      3U

/*** 9-DOF Sensor Data ***/
typedef struct {
    int16_t ax, ay, az;
    int16_t temp_raw;
    int16_t gx, gy, gz;
    int16_t mx, my, mz;
} MPU9250_Raw;

typedef struct {
    float ax_g, ay_g, az_g;          // Acceleration in g
    float gx_dps, gy_dps, gz_dps;    // Angular rate in deg/s
    float mx_ut, my_ut, mz_ut;       // Magnetic flux density in microTesla (uT)
    float temp_c;                    // Die temperature in °C
    float pitch_deg;                 // Tilt pitch angle (deg)
    float roll_deg;                  // Tilt roll angle (deg)
    float heading_deg;               // Tilt-compensated compass heading (0..360 deg)
} MPU9250_Data;

/*** Parameters (Per-Instance State) ***/
typedef struct {
    TWI_Handler* twi;
    uint8_t i2c_addr;
    uint8_t who_am_i;
    uint8_t mag_present;             // 1 if AK8963 responded with 0x48
    float accel_scale;
    float gyro_scale;
    float mag_asa[3];                // Factory sensitivity adjustment factors
    int16_t gx_bias, gy_bias, gz_bias;
    int16_t mx_bias, my_bias, mz_bias;
    float declination_deg;
    MPU9250_Raw raw;
    MPU9250_Data data;
} mpu9250_par;

/*** V-Table (Shared in Flash) ***/
typedef const struct {
    uint8_t (*who_am_i)(mpu9250_par* par);
    void (*set_accel_range)(mpu9250_par* par, uint8_t range);
    void (*set_gyro_range)(mpu9250_par* par, uint8_t range);
    void (*calibrate_gyro)(mpu9250_par* par, uint16_t samples);
    void (*set_mag_offsets)(mpu9250_par* par, int16_t mx_off, int16_t my_off, int16_t mz_off);
    void (*set_declination)(mpu9250_par* par, float deg);
    void (*read_all)(mpu9250_par* par); // Reads Accel + Temp + Gyro + Mag & computes orientation
} mpu9250_run;

/*** Multi-Instance Handle ***/
typedef struct {
    mpu9250_par par;
    mpu9250_run* run;
} MPU9250_Handle;

MPU9250_Handle mpu9250_enable(uint8_t i2c_addr, uint8_t accel_range, uint8_t gyro_range);

#endif
/*** EOF ***/

