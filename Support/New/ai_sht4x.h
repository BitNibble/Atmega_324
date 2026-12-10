/**********************************************************************
    SHT4x (SHT40 / SHT41 / SHT45 High-Accuracy Temp & Humidity I2C Sensor)
Author:   <sergio.salazar.santos@gmail.com>
License:  GNU General Public License
Hardware: Atmega324A (TWI / I2C)
Date:     10/12/2026
**********************************************************************/
#ifndef _SHT4X_H_
	#define _SHT4X_H_

/*** Library ***/
#include "atmega324a.h"
#include "atmega324a_twi.h"

/*** Constant & Macro ***/
#define SHT4X_I2C_ADDR_DEFAULT    0x44 // Standard 7-bit I2C address (0x45 on -B variants)
#define SHT4X_I2C_ADDR_ALT        0x45

// Measurement Commands (Single-Shot)
#define SHT4X_CMD_MEAS_HIGH_PREC  0xFD // High repeatability (~8.3 ms)
#define SHT4X_CMD_MEAS_MED_PREC   0xF6 // Medium repeatability (~4.5 ms)
#define SHT4X_CMD_MEAS_LOW_PREC   0xE0 // Low repeatability (~1.6 ms)

// Control & Diagnostic Commands
#define SHT4X_CMD_READ_SERIAL     0x89 // Read 32-bit unique serial number (6 bytes with CRCs)
#define SHT4X_CMD_SOFT_RESET      0x94 // Soft reset (~1 ms)

// On-Chip Heater Commands (High Precision + Heater Pulse)
#define SHT4X_CMD_HEAT_200MW_1S   0x39 // 200 mW heater for 1.0 s
#define SHT4X_CMD_HEAT_200MW_01S  0x32 // 200 mW heater for 0.1 s
#define SHT4X_CMD_HEAT_110MW_1S   0x2F // 110 mW heater for 1.0 s
#define SHT4X_CMD_HEAT_110MW_01S  0x24 // 110 mW heater for 0.1 s
#define SHT4X_CMD_HEAT_20MW_1S    0x1E //  20 mW heater for 1.0 s
#define SHT4X_CMD_HEAT_20MW_01S   0x15 //  20 mW heater for 0.1 s

/*** Parameters (Per-Instance State) ***/
typedef struct {
    TWI_Handler* twi;
    uint8_t i2c_addr;
    uint8_t precision_cmd;     // SHT4X_CMD_MEAS_HIGH_PREC / MED / LOW
    uint32_t serial_number;    // Unique 32-bit Sensirion serial number
    uint16_t raw_temp;         // Raw 16-bit temperature ticks
    uint16_t raw_rh;           // Raw 16-bit humidity ticks
    float temperature_c;       // Temperature in °C (-45 .. +130 °C)
    float humidity_rh;         // Relative Humidity in %RH (0.0 .. 100.0 %)
    uint8_t crc_ok;            // 1 if both Temp & RH CRC-8 checks passed
} sht4x_par;

/*** V-Table (Shared in Flash) ***/
typedef const struct {
    void (*set_precision)(sht4x_par* par, uint8_t precision_cmd);
    uint8_t (*read)(sht4x_par* par);                      // Trigger measurement, verify CRCs, scale °C & %RH
    uint8_t (*heater_pulse)(sht4x_par* par, uint8_t heat_cmd); // Run condensation-removal heater pulse
    uint32_t (*read_serial)(sht4x_par* par);              // Read 32-bit factory serial number
    void (*soft_reset)(sht4x_par* par);
} sht4x_run;

/*** Multi-Instance Handle ***/
typedef struct {
    sht4x_par par;
    sht4x_run* run;
} SHT4X_Handle;

SHT4X_Handle sht4x_enable(uint8_t i2c_addr, uint8_t precision_cmd);

#endif
/*** EOF ***/

