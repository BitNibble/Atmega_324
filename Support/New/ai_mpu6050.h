/**********************************************************************
    MPU6050 (6-Axis Accelerometer, Gyroscope & Temp I2C IMU)
Author:   <sergio.salazar.santos@gmail.com>
License:  GNU General Public License
Hardware: Atmega324A (TWI / I2C)
Date:     10/12/2026
**********************************************************************/
#ifndef _MPU6050_H_
	#define _MPU6050_H_

/*** Library ***/
#include "atmega324a.h"
#include "atmega324a_twi.h"

/*** Constant & Macro ***/
#define MPU6050_I2C_ADDR_LOW    0x68 // AD0 pin = LOW (Default)
#define MPU6050_I2C_ADDR_HIGH   0x69 // AD0 pin = HIGH

// Key Register Map
#define MPU6050_REG_SMPLRT_DIV  0x19
#define MPU6050_REG_CONFIG      0x1A
#define MPU6050_REG_GYRO_CFG    0x1B
#define MPU6050_REG_ACCEL_CFG   0x1C
#define MPU6050_REG_INT_PIN_CFG 0x37
#define MPU6050_REG_INT_ENABLE  0x38
#define MPU6050_REG_ACCEL_XOUT  0x3B // Start of 14-byte burst (Accel + Temp + Gyro)
#define MPU6050_REG_PWR_MGMT_1  0x6B
#define MPU6050_REG_WHO_AM_I    0x75 // Returns 0x68 (MPU6050/6000) or 0x70 (MPU6500)

// Accelerometer Full-Scale Ranges (AFS_SEL[1:0])
#define MPU6050_ACCEL_2G        0U
#define MPU6050_ACCEL_4G        1U
#define MPU6050_ACCEL_8G        2U
#define MPU6050_ACCEL_16G       3U

// Gyroscope Full-Scale Ranges (FS_SEL[1:0])
#define MPU6050_GYRO_250DPS     0U
#define MPU6050_GYRO_500DPS     1U
#define MPU6050_GYRO_1000DPS    2U
#define MPU6050_GYRO_2000DPS    3U

// Digital Low-Pass Filter Bandwidths (DLPF_CFG[2:0])
#define MPU6050_DLPF_260HZ      0U
#define MPU6050_DLPF_184HZ      1U
#define MPU6050_DLPF_94HZ       2U
#define MPU6050_DLPF_44HZ       3U
#define MPU6050_DLPF_21HZ       4U
#define MPU6050_DLPF_10HZ       5U
#define MPU6050_DLPF_5HZ        6U

/*** Raw & Scaled Sensor Data ***/
typedef struct {
    int16_t ax, ay, az;
    int16_t temp_raw;
    int16_t gx, gy, gz;
} MPU6050_Raw;

typedef struct {
    float ax_g, ay_g, az_g;          // Acceleration in g
    float gx_dps, gy_dps, gz_dps;    // Angular rate in deg/s
    float temp_c;                    // Die temperature in °C
} MPU6050_Data;

/*** Parameters (Per-Instance State) ***/
typedef struct {
    uint8_t i2c_addr;
    uint8_t who_am_i;
    float accel_scale;               // LSB per g
    float gyro_scale;                // LSB per deg/s
    int16_t gx_bias, gy_bias, gz_bias;
    MPU6050_Raw raw;
    MPU6050_Data data;
} mpu6050_par;

/*** V-Table (Shared in Flash) ***/
typedef const struct {
    uint8_t (*who_am_i)(mpu6050_par* par);
    void (*set_accel_range)(mpu6050_par* par, uint8_t range);
    void (*set_gyro_range)(mpu6050_par* par, uint8_t range);
    void (*set_dlpf)(mpu6050_par* par, uint8_t dlpf_cfg);
    void (*set_sample_div)(mpu6050_par* par, uint8_t div);
    void (*calibrate_gyro)(mpu6050_par* par, uint16_t samples);
    void (*read)(mpu6050_par* par);  // 14-byte burst read + physical scaling
    void (*sleep)(mpu6050_par* par, uint8_t enable);
} mpu6050_run;

/*** Multi-Instance Handle ***/
typedef struct {
    mpu6050_par par;
    mpu6050_run* run;
} MPU6050_Handle;

MPU6050_Handle mpu6050_enable(uint8_t i2c_addr, uint8_t accel_range, uint8_t gyro_range);

#endif
/*** EOF ***/

