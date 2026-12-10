/**********************************************************************
    BH1750 / BH1750FVI (Digital Ambient Light Lux I2C Sensor)
Author:   <sergio.salazar.santos@gmail.com>
License:  GNU General Public License
Hardware: Atmega324A (TWI / I2C)
Date:     10/12/2026
**********************************************************************/
#ifndef _BH1750_H_
	#define _BH1750_H_

/*** Library ***/
#include "atmega324a.h"
#include "atmega324a_twi.h"

/*** Constant & Macro ***/
#define BH1750_I2C_ADDR_LOW       0x23 // ADDR pin = LOW / Floating (Default)
#define BH1750_I2C_ADDR_HIGH      0x5C // ADDR pin = HIGH (VCC)

// Power & Reset Opcodes
#define BH1750_CMD_POWER_DOWN     0x00
#define BH1750_CMD_POWER_ON       0x01
#define BH1750_CMD_RESET          0x07

// Measurement Modes
#define BH1750_CONT_HIGH_RES      0x10 // 1.0 lx resolution, ~120 ms conversion
#define BH1750_CONT_HIGH_RES2     0x11 // 0.5 lx resolution, ~120 ms conversion
#define BH1750_CONT_LOW_RES       0x13 // 4.0 lx resolution, ~16 ms conversion
#define BH1750_ONE_TIME_HIGH_RES  0x20 // Single read (1.0 lx), auto power-down
#define BH1750_ONE_TIME_HIGH_RES2 0x21 // Single read (0.5 lx), auto power-down
#define BH1750_ONE_TIME_LOW_RES   0x23 // Single read (4.0 lx), auto power-down

#define BH1750_MTREG_DEFAULT      69U  // Default sensitivity register (31..254)

/*** Parameters (Per-Instance State) ***/
typedef struct {
    TWI_Handler* twi;
    uint8_t i2c_addr;
    uint8_t mode;
    uint8_t mtreg;          // Measurement time sensitivity (31..254, default 69)
    uint16_t raw;           // Raw 16-bit ADC light reading
    float lux;              // Calibrated illuminance in Lux (lx)
} bh1750_par;

/*** V-Table (Shared in Flash) ***/
typedef const struct {
    void (*power_on)(bh1750_par* par);
    void (*power_down)(bh1750_par* par);
    void (*reset)(bh1750_par* par);
    void (*set_mode)(bh1750_par* par, uint8_t mode);
    void (*set_sensitivity)(bh1750_par* par, uint8_t mtreg); // 31..254 (default 69)
    float (*read_lux)(bh1750_par* par);
} bh1750_run;

/*** Multi-Instance Handle ***/
typedef struct {
    bh1750_par par;
    bh1750_run* run;
} BH1750_Handle;

BH1750_Handle bh1750_enable(uint8_t i2c_addr, uint8_t mode);

#endif
/*** EOF ***/

