/**********************************************************************
    AS5600 (12-Bit Contactless Magnetic Rotary Position Sensor)
Author:   <sergio.salazar.santos@gmail.com>
License:  GNU General Public License
Hardware: Atmega324A (TWI / I2C)
Date:     10/12/2026
**********************************************************************/
#ifndef _AS5600_H_
	#define _AS5600_H_

/*** Library ***/
#include "atmega324a.h"
#include "atmega324a_twi.h"

/*** Constant & Macro ***/
#define AS5600_I2C_ADDR         0x36 // Fixed 7-bit I2C slave address
#define AS5600_RESOLUTION       4096 // 12-bit (0..4095)

// Configuration & Status Registers
#define AS5600_REG_ZPOS_H       0x01 // Zero position high byte (12-bit)
#define AS5600_REG_ZPOS_L       0x02 // Zero position low byte
#define AS5600_REG_MPOS_H       0x03 // Max position high byte
#define AS5600_REG_MPOS_L       0x04 // Max position low byte
#define AS5600_REG_CONF_H       0x07 // Watchdog, FTH, SF (Slow Filter)
#define AS5600_REG_CONF_L       0x08 // PWMF, OUTS, HYST, PM (Power Mode)
#define AS5600_REG_STATUS       0x0B // Bit 5: MD (Detected), Bit 4: ML (Too Weak), Bit 3: MH (Too Strong)
#define AS5600_REG_RAW_ANGLE_H  0x0C // Unfiltered 12-bit angle
#define AS5600_REG_RAW_ANGLE_L  0x0D
#define AS5600_REG_ANGLE_H      0x0E // Filtered & scaled 12-bit angle
#define AS5600_REG_ANGLE_L      0x0F
#define AS5600_REG_AGC          0x1A // Automatic Gain Control (0..255; ideal ~128 @ 5V)
#define AS5600_REG_MAGNITUDE_H  0x1B // CORDIC magnetic field magnitude
#define AS5600_REG_MAGNITUDE_L  0x1C

// Status Bitmasks
#define AS5600_STATUS_MD        (1U << 5) // Magnet detected
#define AS5600_STATUS_ML        (1U << 4) // Magnet too weak (increase gain / move closer)
#define AS5600_STATUS_MH        (1U << 3) // Magnet too strong (decrease gain / move further)

/*** Parameters (Per-Instance State) ***/
typedef struct {
    TWI_Handler* twi;
    uint8_t i2c_addr;

    uint16_t raw_angle;       // Raw 12-bit hardware reading (0..4095)
    uint16_t zero_offset;     // Software zero datum (0..4095)
    uint16_t angle_counts;    // Zero-referenced single-turn position (0..4095)
    uint16_t prev_counts;     // Previous single-turn sample for multi-turn tracking
    int16_t turns;            // Full revolution counter (+CW / -CCW)
    int32_t total_counts;     // Continuous unwrapped 12-bit position

    float angle_deg;          // Single-turn angle in degrees (0.0 .. 359.91)
    float total_deg;          // Continuous unwrapped angle in degrees

    uint8_t status;           // STATUS register (MD, ML, MH)
    uint8_t agc;              // Automatic Gain Control value (0..255)
    uint16_t magnitude;       // Magnetic field magnitude (0..4095)
} as5600_par;

/*** V-Table (Shared in Flash) ***/
typedef const struct {
    uint16_t (*read)(as5600_par* par);                 // Read angle, update degrees & multi-turn count
    void (*set_zero_here)(as5600_par* par);            // Set current shaft angle as 0.00° datum
    void (*reset_turns)(as5600_par* par);              // Zero multi-turn counter at current turn
    uint8_t (*magnet_status)(as5600_par* par);         // Read & return STATUS byte (MD/ML/MH)
    uint8_t (*is_magnet_ok)(as5600_par* par);          // 1 if MD==1 and neither ML nor MH is set
    uint8_t (*read_agc)(as5600_par* par);              // Read AGC gain (ideal ~128 at 5V, ~64 at 3.3V)
    uint16_t (*read_magnitude)(as5600_par* par);       // Read CORDIC magnetic magnitude
    void (*set_config)(as5600_par* par, uint16_t conf);// Write 16-bit CONF register (filter/hysteresis/PM)
} as5600_run;

/*** Multi-Instance Handle ***/
typedef struct {
    as5600_par par;
    as5600_run* run;
} AS5600_Handle;

AS5600_Handle as5600_enable(void);

#endif
/*** EOF ***/

