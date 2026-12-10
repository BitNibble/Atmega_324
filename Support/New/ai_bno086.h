/**********************************************************************
    BNO086 (9-DOF VR IMU Sensor Fusion via SHTP over I2C)
Author:   <sergio.salazar.santos@gmail.com>
License:  GNU General Public License
Hardware: Atmega324A (TWI / I2C)
Date:     10/12/2026
**********************************************************************/
#ifndef _BNO086_H_
	#define _BNO086_H_

/*** Library ***/
#include "atmega324a.h"
#include "atmega324a_twi.h"
#include <math.h>

/*** Constant & Macro ***/
#define BNO086_I2C_ADDR_DEFAULT        0x4A // Default 7-bit I2C address on Qwiic/VR IMU boards (0x4B if ADR=1)
#define BNO086_I2C_ADDR_ALT            0x4B

// SHTP Channels
#define BNO086_CH_COMMAND              0U
#define BNO086_CH_EXECUTABLE           1U
#define BNO086_CH_CONTROL              2U // SH-2 Control (Set Feature, Tare, Product ID)
#define BNO086_CH_REPORTS              3U // Input Sensor Reports
#define BNO086_CH_WAKE_REPORTS         4U
#define BNO086_CH_GYRO_ROT_VEC         5U

// SH-2 Control Report IDs (Channel 2)
#define BNO086_SH2_COMMAND_REQ         0xF2
#define BNO086_SH2_SET_FEATURE_CMD     0xFD
#define BNO086_SH2_GET_FEATURE_RESP    0xFC
#define BNO086_SH2_PRODUCT_ID_REQ      0xF9
#define BNO086_SH2_PRODUCT_ID_RESP     0xF8
#define BNO086_SH2_BASE_TIMESTAMP      0xFB

// Sensor Report IDs (Channel 3)
#define BNO086_REPORT_ACCELEROMETER    0x01 // Calibrated accel (m/s^2, Q8)
#define BNO086_REPORT_GYROSCOPE        0x02 // Calibrated gyro (rad/s, Q9)
#define BNO086_REPORT_MAGNETOMETER     0x03 // Calibrated mag (uT, Q4)
#define BNO086_REPORT_LINEAR_ACCEL     0x04 // Gravity-removed linear accel (m/s^2, Q8)
#define BNO086_REPORT_ROTATION_VEC     0x05 // 9-DOF Fused Quaternion (Q14) + Accuracy (Q12)
#define BNO086_REPORT_GRAVITY          0x06 // Gravity vector (m/s^2, Q8)
#define BNO086_REPORT_GAME_ROT_VEC     0x08 // 6-DOF Accel+Gyro Quaternion (no mag drift, Q14)

// SH-2 Command Sub-IDs
#define BNO086_CMD_TARE                0x03

/*** Fused IMU Output Data ***/
typedef struct {
    // Quaternion (Unit-normalized, Q14 decoded)
    float qi, qj, qk, qreal;
    float quat_accuracy_rad;

    // Euler Angles (degrees, derived from Quaternion)
    float roll_deg;
    float pitch_deg;
    float yaw_deg;

    // Calibrated Sensor Vectors
    float ax_ms2, ay_ms2, az_ms2;    // m/s^2
    float lin_ax, lin_ay, lin_az;    // Linear acceleration (m/s^2)
    float gx_rads, gy_rads, gz_rads; // rad/s
    float mx_ut, my_ut, mz_ut;       // microTesla (uT)

    uint8_t accuracy;                // Calibration status (0=Unreliable .. 3=High)
    uint8_t last_report_id;          // Most recently received sensor report ID
} BNO086_Data;

/*** Parameters (Per-Instance State) ***/
typedef struct {
    TWI_Handler* twi;
    uint8_t i2c_addr;
    uint8_t seq_num[6];              // Per-channel SHTP sequence counters
    uint8_t packet_buf[64];          // Compact SHTP RX/TX scratchpad
    BNO086_Data data;
} bno086_par;

/*** V-Table (Shared in Flash) ***/
typedef const struct {
    void (*soft_reset)(bno086_par* par);
    void (*enable_report)(bno086_par* par, uint8_t report_id, uint16_t interval_ms);
    void (*disable_report)(bno086_par* par, uint8_t report_id);
    uint8_t (*poll)(bno086_par* par);   // Read & parse next SHTP packet; returns report ID or 0
    void (*tare_now)(bno086_par* par);  // Zero current 3D orientation (all axes)
} bno086_run;

/*** Multi-Instance Handle ***/
typedef struct {
    bno086_par par;
    bno086_run* run;
} BNO086_Handle;

BNO086_Handle bno086_enable(uint8_t i2c_addr);

#endif
/*** EOF ***/

