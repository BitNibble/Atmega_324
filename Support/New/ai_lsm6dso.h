/**********************************************************************
    LSM6DSO (6-Axis Accelerometer, Gyroscope & Inclination I2C IMU)
Author:   <sergio.salazar.santos@gmail.com>
License:  GNU General Public License
Hardware: Atmega324A (TWI / I2C)
Date:     10/12/2026
**********************************************************************/
#ifndef _LSM6DSO_H_
	#define _LSM6DSO_H_

/*** Library ***/
#include "atmega324a.h"
#include "atmega324a_twi.h"
#include <math.h>

/*** Constant & Macro ***/
#define LSM6DSO_I2C_ADDR_LOW      0x6A // SDO/SA0 pin = LOW (Default on most modules)
#define LSM6DSO_I2C_ADDR_HIGH     0x6B // SDO/SA0 pin = HIGH

// Register Map
#define LSM6DSO_REG_WHO_AM_I      0x0F // Fixed Device ID = 0x6C
#define LSM6DSO_REG_CTRL1_XL      0x10 // Accel ODR[7:4] & FS_XL[3:2]
#define LSM6DSO_REG_CTRL2_G       0x11 // Gyro ODR[7:4] & FS_G[3:1]
#define LSM6DSO_REG_CTRL3_C       0x12 // Bit 6: BDU, Bit 2: IF_INC, Bit 0: SW_RESET
#define LSM6DSO_REG_STATUS        0x1E // Bit 2: TDA, Bit 1: GDA, Bit 0: XLDA
#define LSM6DSO_REG_OUT_TEMP_L    0x20 // Start of 14-byte burst (Temp + Gyro + Accel)
#define LSM6DSO_REG_OUTX_L_G      0x22
#define LSM6DSO_REG_OUTX_L_A      0x28

// Output Data Rates (ODR[7:4])
#define LSM6DSO_ODR_POWER_DOWN    0x00
#define LSM6DSO_ODR_12_5HZ        0x10
#define LSM6DSO_ODR_26HZ          0x20
#define LSM6DSO_ODR_52HZ          0x30
#define LSM6DSO_ODR_104HZ         0x40 // Default
#define LSM6DSO_ODR_208HZ         0x50
#define LSM6DSO_ODR_416HZ         0x60
#define LSM6DSO_ODR_833HZ         0x70

// Accelerometer Full-Scale Ranges (CTRL1_XL[3:2])
#define LSM6DSO_ACCEL_2G          0x00 // 0.061 mg/LSB
#define LSM6DSO_ACCEL_16G         0x04 // 0.488 mg/LSB
#define LSM6DSO_ACCEL_4G          0x08 // 0.122 mg/LSB
#define LSM6DSO_ACCEL_8G          0x0C // 0.244 mg/LSB

// Gyroscope Full-Scale Ranges (CTRL2_G[3:1])
#define LSM6DSO_GYRO_125DPS       0x02 //  4.375 mdps/LSB
#define LSM6DSO_GYRO_250DPS       0x00 //  8.750 mdps/LSB
#define LSM6DSO_GYRO_500DPS       0x04 // 17.500 mdps/LSB
#define LSM6DSO_GYRO_1000DPS      0x08 // 35.000 mdps/LSB
#define LSM6DSO_GYRO_2000DPS      0x0C // 70.000 mdps/LSB

/*** Raw & Scaled Sensor Data ***/
typedef struct {
    int16_t temp_raw;
    int16_t gx, gy, gz;
    int16_t ax, ay, az;
} LSM6DSO_Raw;

typedef struct {
    float ax_g, ay_g, az_g;          // Acceleration in g
    float gx_dps, gy_dps, gz_dps;    // Angular rate in deg/s
    float temp_c;                    // Die temperature in °C
    float pitch_deg;                 // Tilt pitch angle (deg)
    float roll_deg;                  // Tilt roll angle (deg)
} LSM6DSO_Data;

/*** Parameters (Per-Instance State) ***/
typedef struct {
    TWI_Handler* twi;
    uint8_t i2c_addr;
    uint8_t who_am_i;
    uint8_t accel_odr;
    uint8_t accel_fs;
    uint8_t gyro_odr;
    uint8_t gyro_fs;
    float accel_g_per_lsb;
    float gyro_dps_per_lsb;
    int16_t gx_bias, gy_bias, gz_bias;
    LSM6DSO_Raw raw;
    LSM6DSO_Data data;
} lsm6dso_par;

/*** V-Table (Shared in Flash) ***/
typedef const struct {
    uint8_t (*who_am_i)(lsm6dso_par* par);
    void (*set_accel_config)(lsm6dso_par* par, uint8_t odr, uint8_t fs);
    void (*set_gyro_config)(lsm6dso_par* par, uint8_t odr, uint8_t fs);
    void (*calibrate_gyro)(lsm6dso_par* par, uint16_t samples);
    uint8_t (*data_ready)(lsm6dso_par* par);
    void (*read)(lsm6dso_par* par); // 14-byte burst read + scaling + pitch/roll
    void (*soft_reset)(lsm6dso_par* par);
} lsm6dso_run;

/*** Multi-Instance Handle ***/
typedef struct {
    lsm6dso_par par;
    lsm6dso_run* run;
} LSM6DSO_Handle;

LSM6DSO_Handle lsm6dso_enable(uint8_t i2c_addr, uint8_t accel_fs, uint8_t gyro_fs);

#endif
/*** EOF ***/

