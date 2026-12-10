/**********************************************************************
    ADXL345 (GY-291 3-Axis Digital Accelerometer & Tilt I2C Sensor)
Author:   <sergio.salazar.santos@gmail.com>
License:  GNU General Public License
Hardware: Atmega324A (TWI / I2C)
Date:     10/12/2026
**********************************************************************/
#ifndef _ADXL345_H_
	#define _ADXL345_H_

/*** Library ***/
#include "atmega324a.h"
#include "atmega324a_twi.h"
#include <math.h>

/*** Constant & Macro ***/
#define ADXL345_I2C_ADDR_ALT     0x53 // SDO / ALT ADDRESS pin = LOW (Default on GY-291)
#define ADXL345_I2C_ADDR_MAIN    0x1D // SDO / ALT ADDRESS pin = HIGH

// Register Map
#define ADXL345_REG_DEVID        0x00 // Fixed Device ID = 0xE5
#define ADXL345_REG_THRESH_TAP   0x1D // Tap threshold (62.5 mg/LSB)
#define ADXL345_REG_OFSX         0x1E // X-axis hardware offset (15.6 mg/LSB)
#define ADXL345_REG_OFSY         0x1F // Y-axis hardware offset (15.6 mg/LSB)
#define ADXL345_REG_OFSZ         0x20 // Z-axis hardware offset (15.6 mg/LSB)
#define ADXL345_REG_DUR          0x21 // Tap duration (625 us/LSB)
#define ADXL345_REG_LATENT       0x22 // Double-tap latency (1.25 ms/LSB)
#define ADXL345_REG_WINDOW       0x23 // Double-tap window (1.25 ms/LSB)
#define ADXL345_REG_THRESH_ACT   0x24 // Activity threshold (62.5 mg/LSB)
#define ADXL345_REG_THRESH_INACT 0x25 // Inactivity threshold (62.5 mg/LSB)
#define ADXL345_REG_TIME_INACT   0x26 // Inactivity time (1 s/LSB)
#define ADXL345_REG_ACT_INACT_CTL 0x27
#define ADXL345_REG_THRESH_FF    0x28 // Free-fall threshold (62.5 mg/LSB, ~0.3-0.6g)
#define ADXL345_REG_TIME_FF      0x29 // Free-fall minimum time (5 ms/LSB)
#define ADXL345_REG_TAP_AXES     0x2A
#define ADXL345_REG_BW_RATE      0x2C // Output data rate & power mode
#define ADXL345_REG_POWER_CTL    0x2D // Bit 3: Measure mode
#define ADXL345_REG_INT_ENABLE   0x2E
#define ADXL345_REG_INT_MAP      0x2F
#define ADXL345_REG_INT_SOURCE   0x30
#define ADXL345_REG_DATA_FORMAT  0x31 // Bit 3: FULL_RES, Bits [1:0]: Range
#define ADXL345_REG_DATAX0       0x32 // Start of 6-byte burst (X0, X1, Y0, Y1, Z0, Z1)
#define ADXL345_REG_FIFO_CTL     0x38

// Full-Scale Ranges (DATA_FORMAT[1:0])
#define ADXL345_RANGE_2G         0x00
#define ADXL345_RANGE_4G         0x01
#define ADXL345_RANGE_8G         0x02
#define ADXL345_RANGE_16G        0x03

// Output Data Rates (BW_RATE[3:0])
#define ADXL345_ODR_12_5HZ       0x07
#define ADXL345_ODR_25HZ         0x08
#define ADXL345_ODR_50HZ         0x09
#define ADXL345_ODR_100HZ        0x0A // Default
#define ADXL345_ODR_200HZ        0x0B
#define ADXL345_ODR_400HZ        0x0C
#define ADXL345_ODR_800HZ        0x0D

// Interrupt Source Flags (INT_SOURCE)
#define ADXL345_INT_DATA_READY   (1U << 7)
#define ADXL345_INT_SINGLE_TAP   (1U << 6)
#define ADXL345_INT_DOUBLE_TAP   (1U << 5)
#define ADXL345_INT_ACTIVITY     (1U << 4)
#define ADXL345_INT_INACTIVITY   (1U << 3)
#define ADXL345_INT_FREE_FALL    (1U << 2)

/*** Parameters (Per-Instance State) ***/
typedef struct {
    TWI_Handler* twi;
    uint8_t i2c_addr;
    uint8_t dev_id;
    uint8_t range;

    int16_t raw_x, raw_y, raw_z; // Signed 13-bit full-resolution counts (3.9 mg/LSB)
    float ax_g, ay_g, az_g;      // Acceleration in g
    float pitch_deg;             // Pitch inclination angle (-180 .. +180 deg)
    float roll_deg;              // Roll inclination angle (-180 .. +180 deg)
} adxl345_par;

/*** V-Table (Shared in Flash) ***/
typedef const struct {
    uint8_t (*device_id)(adxl345_par* par);
    void (*set_range)(adxl345_par* par, uint8_t range);
    void (*set_odr)(adxl345_par* par, uint8_t odr);
    void (*read)(adxl345_par* par);                         // 6-byte burst read + g + pitch/roll
    void (*calibrate_flat)(adxl345_par* par, uint8_t samples); // Auto-trim OFSX/OFSY/OFSZ (Z=+1g)
    void (*enable_tap_freefall)(adxl345_par* par);          // Configure single/double tap + free-fall
    uint8_t (*read_int_source)(adxl345_par* par);           // Read & clear INT_SOURCE event flags
    void (*standby)(adxl345_par* par);
    void (*measure)(adxl345_par* par);
} adxl345_run;

/*** Multi-Instance Handle ***/
typedef struct {
    adxl345_par par;
    adxl345_run* run;
} ADXL345_Handle;

ADXL345_Handle adxl345_enable(uint8_t i2c_addr, uint8_t range, uint8_t odr);

#endif
/*** EOF ***/

