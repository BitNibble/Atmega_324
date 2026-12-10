/**********************************************************************
    BMP180 (GY-68 Barometric Pressure, Temperature & Altitude I2C Sensor)
Author:   <sergio.salazar.santos@gmail.com>
License:  GNU General Public License
Hardware: Atmega324A (TWI / I2C)
Date:     10/12/2026
**********************************************************************/
#ifndef _BMP180_H_
	#define _BMP180_H_

/*** Library ***/
#include "atmega324a.h"
#include "atmega324a_twi.h"
#include <math.h>

/*** Constant & Macro ***/
#define BMP180_I2C_ADDR         0x77 // Fixed 7-bit I2C address

// Register Map
#define BMP180_REG_CAL_START    0xAA // 22 bytes (11 x 16-bit calibration words)
#define BMP180_REG_CHIP_ID      0xD0 // Returns 0x55
#define BMP180_REG_SOFT_RESET   0xE0 // Write 0xB6 to reset
#define BMP180_REG_CTRL_MEAS    0xF4
#define BMP180_REG_OUT_MSB      0xF6
#define BMP180_REG_OUT_LSB      0xF7
#define BMP180_REG_OUT_XLSB     0xF8

// Measurement Commands
#define BMP180_CMD_TEMP         0x2E
#define BMP180_CMD_PRESS_BASE   0x34

// Oversampling Modes (OSS = 0..3)
#define BMP180_OSS_ULTRA_LOW    0U // 1 sample, 4.5 ms conversion
#define BMP180_OSS_STANDARD     1U // 2 samples, 7.5 ms conversion
#define BMP180_OSS_HIGH_RES     2U // 4 samples, 13.5 ms conversion
#define BMP180_OSS_ULTRA_HIGH   3U // 8 samples, 25.5 ms conversion

/*** Factory Calibration Coefficients ***/
typedef struct {
    int16_t ac1;
    int16_t ac2;
    int16_t ac3;
    uint16_t ac4;
    uint16_t ac5;
    uint16_t ac6;
    int16_t b1;
    int16_t b2;
    int16_t mb;
    int16_t mc;
    int16_t md;
} BMP180_Calib;

/*** Parameters (Per-Instance State) ***/
typedef struct {
    uint8_t i2c_addr;
    uint8_t oss;               // Oversampling setting (0..3)
    BMP180_Calib cal;          // Factory PROM calibration coefficients
    int32_t b5;                // Intermediate temperature factor for pressure math
    int32_t pressure_pa;       // Compensated pressure in Pascals (Pa)
    float pressure_hpa;        // Compensated pressure in hPa / mbar
    float temperature_c;       // Compensated temperature in °C
    float sea_level_pa;        // Reference sea-level pressure (default 101325.0 Pa)
    float altitude_m;          // Calculated barometric altitude in meters
} bmp180_par;

/*** V-Table (Shared in Flash) ***/
typedef const struct {
    uint8_t (*chip_id)(bmp180_par* par);
    void (*set_oss)(bmp180_par* par, uint8_t oss);
    void (*set_sea_level_pa)(bmp180_par* par, float pa);
    float (*read_temperature)(bmp180_par* par);
    int32_t (*read_pressure)(bmp180_par* par);
    void (*read_all)(bmp180_par* par); // Updates temperature_c, pressure_pa, pressure_hpa, altitude_m
    void (*soft_reset)(bmp180_par* par);
} bmp180_run;

/*** Multi-Instance Handle ***/
typedef struct {
    bmp180_par par;
    bmp180_run* run;
} BMP180_Handle;

BMP180_Handle bmp180_enable(uint8_t oss);

#endif
/*** EOF ***/

