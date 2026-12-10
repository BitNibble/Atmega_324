/**********************************************************************
    L3G4200D (3-Axis Digital Angular Rate Gyroscope I2C Sensor)
Author:   <sergio.salazar.santos@gmail.com>
License:  GNU General Public License
Hardware: Atmega324A (TWI / I2C)
Date:     10/12/2026
**********************************************************************/
#ifndef _L3G4200D_H_
	#define _L3G4200D_H_

/*** Library ***/
#include "atmega324a.h"
#include "atmega324a_twi.h"

/*** Constant & Macro ***/
#define L3G4200D_I2C_ADDR_HIGH     0x69 // SDO pin = HIGH / Floating (Default on breakout boards)
#define L3G4200D_I2C_ADDR_LOW      0x68 // SDO pin = LOW
#define L3G4200D_WHO_AM_I_VAL      0xD3
#define L3G4200D_AUTO_INCREMENT    0x80U // MSB = 1 enables address auto-increment on I2C burst reads

// Register Map
#define L3G4200D_REG_WHO_AM_I      0x0F // Fixed Device ID = 0xD3
#define L3G4200D_REG_CTRL_REG1     0x20 // DR[7:6], BW[5:4], PD[3], Zen[2], Yen[1], Xen[0]
#define L3G4200D_REG_CTRL_REG2     0x21 // High-pass filter mode & cutoff
#define L3G4200D_REG_CTRL_REG3     0x22 // Interrupt & Data-Ready control
#define L3G4200D_REG_CTRL_REG4     0x23 // BDU[7], BLE[6], FS[5:4]
#define L3G4200D_REG_CTRL_REG5     0x24 // FIFO & HPF enable
#define L3G4200D_REG_OUT_TEMP      0x26 // Die temperature (-1 LSB/°C)
#define L3G4200D_REG_STATUS_REG    0x27 // ZYXDA = bit 3
#define L3G4200D_REG_OUT_X_L       0x28 // Start of 6-byte gyro burst (X_L..Z_H)

// Full-Scale Angular Rate Ranges (CTRL_REG4[5:4])
#define L3G4200D_FS_250DPS         0x00 //  8.75 mdps/LSB
#define L3G4200D_FS_500DPS         0x10 // 17.50 mdps/LSB
#define L3G4200D_FS_2000DPS        0x20 // 70.00 mdps/LSB

// Output Data Rates (CTRL_REG1[7:6])
#define L3G4200D_ODR_100HZ         0x00
#define L3G4200D_ODR_200HZ         0x40
#define L3G4200D_ODR_400HZ         0x80
#define L3G4200D_ODR_800HZ         0xC0

/*** Parameters (Per-Instance State) ***/
typedef struct {
    TWI_Handler* twi;
    uint8_t i2c_addr;
    uint8_t who_am_i;
    uint8_t ctrl1;
    uint8_t fs_bits;
    float dps_per_lsb;             // 0.00875f, 0.01750f, or 0.07000f

    int16_t raw_x, raw_y, raw_z;
    int16_t bias_x, bias_y, bias_z;
    float gx_dps, gy_dps, gz_dps;  // Angular velocity in deg/s
    int8_t temp_c;                 // Relative die temperature (°C)
} l3g4200d_par;

/*** V-Table (Shared in Flash) ***/
typedef const struct {
    uint8_t (*who_am_i)(l3g4200d_par* par);
    void (*set_range)(l3g4200d_par* par, uint8_t fs_bits);
    void (*set_odr)(l3g4200d_par* par, uint8_t odr_bits);
    void (*calibrate_gyro)(l3g4200d_par* par, uint16_t samples);
    uint8_t (*data_ready)(l3g4200d_par* par);
    void (*read)(l3g4200d_par* par); // Reads Temp, Status & X/Y/Z angular rate (deg/s)
    void (*power_down)(l3g4200d_par* par, uint8_t sleep);
} l3g4200d_run;

/*** Multi-Instance Handle ***/
typedef struct {
    l3g4200d_par par;
    l3g4200d_run* run;
} L3G4200D_Handle;

L3G4200D_Handle l3g4200d_enable(uint8_t i2c_addr, uint8_t fs_bits, uint8_t odr_bits);

#endif
/*** EOF ***/

