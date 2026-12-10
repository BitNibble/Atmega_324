/**********************************************************************
    BNO055 (Bosch GY-BNO055 9-DOF Absolute Orientation I2C IMU)
Author:   <sergio.salazar.santos@gmail.com>
License:  GNU General Public License
Hardware: Atmega324A (TWI / I2C)
Date:     10/12/2026
**********************************************************************/
#ifndef _BNO055_H_
	#define _BNO055_H_

/*** Library ***/
#include "atmega324a.h"
#include "atmega324a_twi.h"

/*** Constant & Macro ***/
#define BNO055_I2C_ADDR_LOW         0x28 // COM3 / ADR pin = LOW (Default on GY-BNO055)
#define BNO055_I2C_ADDR_HIGH        0x29 // COM3 / ADR pin = HIGH
#define BNO055_CHIP_ID_VAL          0xA0

// Page 0 Register Map
#define BNO055_REG_CHIP_ID          0x00 // Returns 0xA0
#define BNO055_REG_PAGE_ID          0x07
#define BNO055_REG_ACC_DATA_X_LSB   0x08 // 18-byte raw burst (Accel + Mag + Gyro)
#define BNO055_REG_EUL_HEADING_LSB  0x1A // 28-byte fusion burst (Euler + Quat + LinAcc + Grav)
#define BNO055_REG_TEMP             0x34 // Temperature in °C (1 LSB = 1 °C)
#define BNO055_REG_CALIB_STAT       0x35 // Bits [7:6]=SYS, [5:4]=GYR, [3:2]=ACC, [1:0]=MAG (0..3)
#define BNO055_REG_SYS_STATUS       0x39
#define BNO055_REG_SYS_ERR          0x3A
#define BNO055_REG_UNIT_SEL         0x3B // 0x00 = m/s^2, deg/s, deg, °C, Windows orientation
#define BNO055_REG_OPR_MODE         0x3D
#define BNO055_REG_PWR_MODE         0x3E
#define BNO055_REG_SYS_TRIGGER      0x3F
#define BNO055_REG_AXIS_MAP_CONFIG  0x41
#define BNO055_REG_AXIS_MAP_SIGN    0x42
#define BNO055_REG_CALIB_OFFSET     0x55 // 22 bytes (0x55..0x6A): Acc/Mag/Gyro offsets & radii

// Operating Modes (OPR_MODE[3:0])
#define BNO055_MODE_CONFIG          0x00
#define BNO055_MODE_ACCONLY         0x01
#define BNO055_MODE_MAGONLY         0x02
#define BNO055_MODE_GYRONLY         0x03
#define BNO055_MODE_ACCMAG          0x04
#define BNO055_MODE_ACCGYRO         0x05
#define BNO055_MODE_MAGGYRO         0x06
#define BNO055_MODE_AMG             0x07
#define BNO055_MODE_IMUPLUS         0x08 // 6-DOF Relative Orientation (Accel + Gyro, no Mag)
#define BNO055_MODE_COMPASS         0x09 // Tilt-compensated Compass (Accel + Mag)
#define BNO055_MODE_M4G             0x0A // Magnet for Gyro (Accel + Mag)
#define BNO055_MODE_NDOF_FMC_OFF    0x0B // 9-DOF Fusion without Fast Magnetometer Calibration
#define BNO055_MODE_NDOF            0x0C // Full 9-DOF Absolute Orientation Fusion (Default)

// Power Modes (PWR_MODE[1:0])
#define BNO055_PWR_NORMAL           0x00
#define BNO055_PWR_LOW              0x01
#define BNO055_PWR_SUSPEND          0x02

/*** Calibration Status (0 = Uncalibrated .. 3 = Fully Calibrated) ***/
typedef struct {
    uint8_t sys;
    uint8_t gyro;
    uint8_t accel;
    uint8_t mag;
} BNO055_CalibStat;

/*** Fused & Raw Sensor Data ***/
typedef struct {
    // Euler Angles (degrees)
    float heading_deg;               // 0.0 .. 360.0 deg
    float roll_deg;                  // -90.0 .. +90.0 deg
    float pitch_deg;                 // -180.0 .. +180.0 deg

    // Unit Quaternion (1 LSB = 2^-14)
    float qw, qx, qy, qz;

    // Gravity-Compensated Linear Acceleration & Gravity Vector (m/s^2)
    float lin_ax, lin_ay, lin_az;
    float grav_x, grav_y, grav_z;

    // Raw Calibrated Vectors (m/s^2, uT, deg/s)
    float ax_ms2, ay_ms2, az_ms2;
    float mx_ut, my_ut, mz_ut;
    float gx_dps, gy_dps, gz_dps;

    int8_t temp_c;
} BNO055_Data;

/*** Parameters (Per-Instance State) ***/
typedef struct {
    TWI_Handler* twi;
    uint8_t i2c_addr;
    uint8_t chip_id;
    uint8_t op_mode;
    BNO055_CalibStat calib;
    BNO055_Data data;
} bno055_par;

/*** V-Table (Shared in Flash) ***/
typedef const struct {
    uint8_t (*chip_id)(bno055_par* par);
    void (*set_mode)(bno055_par* par, uint8_t op_mode);
    void (*set_ext_crystal)(bno055_par* par, uint8_t use_ext_32khz);
    void (*read_fusion)(bno055_par* par);      // Reads Euler, Quat, Linear Accel, Gravity & Calib
    void (*read_raw_sensors)(bno055_par* par); // Reads Accel (m/s^2), Mag (uT), Gyro (dps) & Temp
    void (*read_calib_status)(bno055_par* par);
    uint8_t (*is_fully_calibrated)(bno055_par* par);
    void (*get_calib_profile)(bno055_par* par, uint8_t buf22[22]);
    void (*set_calib_profile)(bno055_par* par, const uint8_t buf22[22]);
    void (*soft_reset)(bno055_par* par);
} bno055_run;

/*** Multi-Instance Handle ***/
typedef struct {
    bno055_par par;
    bno055_run* run;
} BNO055_Handle;

BNO055_Handle bno055_enable(uint8_t i2c_addr, uint8_t op_mode);

#endif
/*** EOF ***/

