/**********************************************************************
    SHT3x (SHT30 / SHT31 / SHT35 High-Accuracy Temp & Humidity I2C Sensor)
Author:   <sergio.salazar.santos@gmail.com>
License:  GNU General Public License
Hardware: Atmega324A (TWI / I2C)
Date:     10/12/2026
**********************************************************************/
#ifndef _SHT3X_H_
	#define _SHT3X_H_

/*** Library ***/
#include "atmega324a.h"
#include "atmega324a_twi.h"

/*** Constant & Macro ***/
#define SHT3X_I2C_ADDR_LOW          0x44 // ADDR pin = LOW (Default)
#define SHT3X_I2C_ADDR_HIGH         0x45 // ADDR pin = HIGH

// Single-Shot Measurement Commands (No Clock Stretching)
#define SHT3X_CMD_SINGLE_HIGH       0x2400U // High repeatability (~15.5 ms)
#define SHT3X_CMD_SINGLE_MED        0x240BU // Medium repeatability (~6.5 ms)
#define SHT3X_CMD_SINGLE_LOW        0x2416U // Low repeatability (~4.5 ms)

// Periodic Measurement Commands (High Repeatability)
#define SHT3X_CMD_PERIODIC_05MPS    0x2032U // 0.5 measurements per second
#define SHT3X_CMD_PERIODIC_1MPS     0x2130U // 1.0 measurement per second
#define SHT3X_CMD_PERIODIC_2MPS     0x2236U // 2.0 measurements per second
#define SHT3X_CMD_PERIODIC_4MPS     0x2334U // 4.0 measurements per second
#define SHT3X_CMD_PERIODIC_10MPS    0x2737U // 10.0 measurements per second
#define SHT3X_CMD_FETCH_DATA        0xE000U // Fetch periodic measurement result
#define SHT3X_CMD_STOP_PERIODIC     0x3093U // Stop periodic acquisition (ART/Break)

// Control & Diagnostic Commands
#define SHT3X_CMD_HEATER_ON         0x306DU // Enable internal condensation heater
#define SHT3X_CMD_HEATER_OFF        0x3066U // Disable internal heater
#define SHT3X_CMD_READ_STATUS       0xF32DU // Read 16-bit status register
#define SHT3X_CMD_CLEAR_STATUS      0x3041U // Clear status flags
#define SHT3X_CMD_SOFT_RESET        0x30A2U // Soft reset (~1.5 ms)

/*** Parameters (Per-Instance State) ***/
typedef struct {
    TWI_Handler* twi;
    uint8_t i2c_addr;
    uint16_t single_cmd;       // SHT3X_CMD_SINGLE_HIGH / MED / LOW
    uint16_t status;           // Latest 16-bit SHT3x status register
    uint16_t raw_temp;         // Raw 16-bit temperature ticks
    uint16_t raw_rh;           // Raw 16-bit humidity ticks
    float temperature_c;       // Temperature in °C (-45 .. +130 °C)
    float humidity_rh;         // Relative Humidity in %RH (0.0 .. 100.0 %)
    uint8_t crc_ok;            // 1 if both Temp & RH CRC-8 checks passed
} sht3x_par;

/*** V-Table (Shared in Flash) ***/
typedef const struct {
    void (*set_repeatability)(sht3x_par* par, uint16_t single_cmd);
    uint8_t (*read)(sht3x_par* par);                         // Single-shot read + CRC verify + scale
    void (*start_periodic)(sht3x_par* par, uint16_t mps_cmd);// Start periodic acquisition mode
    uint8_t (*fetch_periodic)(sht3x_par* par);               // Fetch latest periodic sample (0xE000)
    void (*stop_periodic)(sht3x_par* par);
    void (*heater)(sht3x_par* par, uint8_t enable);
    uint16_t (*read_status)(sht3x_par* par);
    void (*clear_status)(sht3x_par* par);
    void (*soft_reset)(sht3x_par* par);
} sht3x_run;

/*** Multi-Instance Handle ***/
typedef struct {
    sht3x_par par;
    sht3x_run* run;
} SHT3X_Handle;

SHT3X_Handle sht3x_enable(uint8_t i2c_addr, uint16_t single_cmd);

#endif
/*** EOF ***/

