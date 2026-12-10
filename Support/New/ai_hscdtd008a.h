/**********************************************************************
    HSCDTD008A (Alps 3-Axis Geomagnetic Compass I2C Sensor)
Author:   <sergio.salazar.santos@gmail.com>
License:  GNU General Public License
Hardware: Atmega324A (TWI / I2C)
Date:     10/12/2026
**********************************************************************/
#ifndef _HSCDTD008A_H_
	#define _HSCDTD008A_H_

/*** Library ***/
#include "atmega324a.h"
#include "atmega324a_twi.h"
#include <math.h>

/*** Constant & Macro ***/
#define HSCDTD008A_I2C_ADDR         0x0C // Fixed 7-bit I2C slave address
#define HSCDTD008A_WHO_AM_I_VAL     0x49

// Register Map
#define HSCDTD008A_REG_SELF_TEST    0x0C // Self-test response register
#define HSCDTD008A_REG_MORE_INFO    0x0D // Returns 0x11
#define HSCDTD008A_REG_MORE_INFO_ALPS 0x0E // Returns 0x15
#define HSCDTD008A_REG_WHO_AM_I     0x0F // Returns 0x49
#define HSCDTD008A_REG_OUT_X_L      0x10 // Start of 6-byte burst (X_L, X_H, Y_L, Y_H, Z_L, Z_H)
#define HSCDTD008A_REG_STATUS       0x18 // Bit 6: DRDY, Bit 5: DOR
#define HSCDTD008A_REG_CTRL1        0x1B // Bit 7: PC (1=Active), Bit 4:3 ODR, Bit 1: FS (1=Force)
#define HSCDTD008A_REG_CTRL2        0x1C // Bit 3: DEN (DRDY pin enable)
#define HSCDTD008A_REG_CTRL3        0x1D // Bit 7: SRST, Bit 6: FRC, Bit 5: STC, Bit 1: TCS
#define HSCDTD008A_REG_CTRL4        0x1E // Bit 4: RS (1 = 15-bit, 0 = 14-bit), Bit 3: AS
#define HSCDTD008A_REG_OFF_X_L      0x20 // Hardware X/Y/Z offset registers (0x20..0x25)
#define HSCDTD008A_REG_TEMP         0x31 // Internal temperature sensor (°C)

// Output Data Rates (CTRL1[4:3])
#define HSCDTD008A_ODR_0_5HZ        0x00
#define HSCDTD008A_ODR_10HZ         0x08 // Default
#define HSCDTD008A_ODR_20HZ         0x10
#define HSCDTD008A_ODR_100HZ        0x18

/*** Parameters (Per-Instance State) ***/
typedef struct {
    TWI_Handler* twi;
    uint8_t i2c_addr;
    uint8_t who_am_i;
    uint8_t ctrl1;

    int16_t raw_x, raw_y, raw_z;     // Signed 15-bit counts (-16384 .. +16383)
    int16_t off_x, off_y, off_z;     // Hard-iron calibration offsets
    float mx_ut, my_ut, mz_ut;       // Magnetic field in microTesla (0.15 uT/LSB)
    float mx_g, my_g, mz_g;          // Magnetic field in Gauss (100 uT = 1 G)
    float declination_deg;           // Local magnetic declination (degrees)
    float heading_deg;               // Compass heading (0.0 .. 359.9 deg)
    int8_t temp_c;                   // Die temperature (°C)
} hscdtd008a_par;

/*** V-Table (Shared in Flash) ***/
typedef const struct {
    uint8_t (*who_am_i)(hscdtd008a_par* par);
    void (*set_odr)(hscdtd008a_par* par, uint8_t odr_bits);
    uint8_t (*data_ready)(hscdtd008a_par* par);
    void (*read)(hscdtd008a_par* par);                 // Read X/Y/Z + Temp, scale uT/Gauss & Heading
    void (*force_measure)(hscdtd008a_par* par);        // Trigger single-shot forced measurement & read
    void (*set_offsets)(hscdtd008a_par* par, int16_t ox, int16_t oy, int16_t oz);
    void (*set_declination)(hscdtd008a_par* par, float deg);
    void (*standby)(hscdtd008a_par* par);
    void (*active)(hscdtd008a_par* par);
    void (*soft_reset)(hscdtd008a_par* par);
} hscdtd008a_run;

/*** Multi-Instance Handle ***/
typedef struct {
    hscdtd008a_par par;
    hscdtd008a_run* run;
} HSCDTD008A_Handle;

HSCDTD008A_Handle hscdtd008a_enable(uint8_t odr_bits);

#endif
/*** EOF ***/

