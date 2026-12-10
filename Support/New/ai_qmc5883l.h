/**********************************************************************
    QMC5883L (GY-271 3-Axis Digital Magnetometer & Compass I2C Sensor)
Author:   <sergio.salazar.santos@gmail.com>
License:  GNU General Public License
Hardware: Atmega324A (TWI / I2C)
Date:     10/12/2026
**********************************************************************/
#ifndef _QMC5883L_H_
	#define _QMC5883L_H_

/*** Library ***/
#include "atmega324a.h"
#include "atmega324a_twi.h"
#include <math.h>

/*** Constant & Macro ***/
#define QMC5883L_I2C_ADDR         0x0D // Fixed 7-bit I2C slave address

// Register Map
#define QMC5883L_REG_XOUT_L       0x00 // 6-byte burst: X_L, X_H, Y_L, Y_H, Z_L, Z_H
#define QMC5883L_REG_STATUS       0x06 // Bit 0: DRDY, Bit 1: OVL, Bit 2: DOR
#define QMC5883L_REG_TOUT_L       0x07 // Relative temperature LSB
#define QMC5883L_REG_TOUT_H       0x08 // Relative temperature MSB
#define QMC5883L_REG_CTRL1        0x09 // OSR[7:6], RNG[5:4], ODR[3:2], MODE[1:0]
#define QMC5883L_REG_CTRL2        0x0A // Bit 7: SOFT_RST, Bit 6: ROL_PNT, Bit 0: INT_ENB
#define QMC5883L_REG_SET_RESET    0x0B // Must be set to 0x01 per datasheet
#define QMC5883L_REG_CHIP_ID      0x0D // Returns 0xFF

// Operating Modes (CTRL1[1:0])
#define QMC5883L_MODE_STANDBY     0x00
#define QMC5883L_MODE_CONTINUOUS  0x01

// Output Data Rates (CTRL1[3:2])
#define QMC5883L_ODR_10HZ         0x00
#define QMC5883L_ODR_50HZ         0x04
#define QMC5883L_ODR_100HZ        0x08
#define QMC5883L_ODR_200HZ        0x0C

// Full-Scale Magnetic Ranges (CTRL1[5:4])
#define QMC5883L_RNG_2G           0x00 // +-2 Gauss (12000 LSB/G)
#define QMC5883L_RNG_8G           0x10 // +-8 Gauss (3000 LSB/G)

// Oversampling Ratios (CTRL1[7:6])
#define QMC5883L_OSR_512          0x00
#define QMC5883L_OSR_256          0x40
#define QMC5883L_OSR_128          0x80
#define QMC5883L_OSR_64           0xC0

/*** Parameters (Per-Instance State) ***/
typedef struct {
    TWI_Handler* twi;
    uint8_t i2c_addr;
    uint8_t chip_id;
    uint8_t ctrl1;
    float lsb_per_gauss;        // 12000.0f (+-2G) or 3000.0f (+-8G)

    int16_t raw_x, raw_y, raw_z;
    int16_t off_x, off_y, off_z; // Hard-iron zero offsets
    float mx_g, my_g, mz_g;      // Calibrated magnetic field in Gauss
    float declination_deg;       // Local magnetic declination correction (degrees)
    float heading_deg;           // Compass azimuth (0.0 .. 359.9 deg)
    uint8_t overflow;            // 1 if magnetic sensor saturated (OVL bit)
} qmc5883l_par;

/*** V-Table (Shared in Flash) ***/
typedef const struct {
    uint8_t (*chip_id)(qmc5883l_par* par);
    uint8_t (*data_ready)(qmc5883l_par* par);
    uint8_t (*read)(qmc5883l_par* par);           // Read X/Y/Z, apply offsets, compute Gauss & Heading
    void (*set_config)(qmc5883l_par* par, uint8_t odr, uint8_t rng, uint8_t osr);
    void (*set_offsets)(qmc5883l_par* par, int16_t ox, int16_t oy, int16_t oz);
    void (*set_declination)(qmc5883l_par* par, float deg);
    void (*standby)(qmc5883l_par* par);
    void (*continuous)(qmc5883l_par* par);
    void (*soft_reset)(qmc5883l_par* par);
} qmc5883l_run;

/*** Multi-Instance Handle ***/
typedef struct {
    qmc5883l_par par;
    qmc5883l_run* run;
} QMC5883L_Handle;

QMC5883L_Handle qmc5883l_enable(uint8_t odr, uint8_t rng, uint8_t osr);

#endif
/*** EOF ***/

