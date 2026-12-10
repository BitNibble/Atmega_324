/**********************************************************************
    SCD4x (Sensirion SCD40 / SCD41 True CO2, Temp & Humidity I2C Sensor)
Author:   <sergio.salazar.santos@gmail.com>
License:  GNU General Public License
Hardware: Atmega324A (TWI / I2C)
Date:     10/12/2026
**********************************************************************/
#ifndef _SCD4X_H_
	#define _SCD4X_H_

/*** Library ***/
#include "atmega324a.h"
#include "atmega324a_twi.h"

/*** Constant & Macro ***/
#define SCD4X_I2C_ADDR                  0x62 // Fixed 7-bit I2C slave address

// Basic Periodic & Measurement Commands
#define SCD4X_CMD_START_PERIODIC        0x21B1U // 5-second update interval
#define SCD4X_CMD_READ_MEASUREMENT      0xEC05U // Read CO2 (ppm), Temp, Humidity (9 bytes)
#define SCD4X_CMD_STOP_PERIODIC         0x3F86U // Stop periodic measurement (wait 500 ms)

// On-Chip Output Compensation Commands (Must be sent while idle/stopped)
#define SCD4X_CMD_SET_TEMP_OFFSET       0x241DU // Default 4.0 °C self-heating offset
#define SCD4X_CMD_GET_TEMP_OFFSET       0x2318U
#define SCD4X_CMD_SET_ALTITUDE          0x2427U // Sensor altitude in meters
#define SCD4X_CMD_GET_ALTITUDE          0x2322U
#define SCD4X_CMD_SET_AMBIENT_PRESSURE  0xE000U // Live pressure in hPa / mbar (can be sent while running!)

// Field Calibration Commands (Must be sent while idle/stopped)
#define SCD4X_CMD_PERFORM_FRC           0x362FU // Forced Recalibration (takes 400 ms)
#define SCD4X_CMD_SET_ASC_ENABLED       0x2416U // Automatic Self-Calibration (1 = ON, 0 = OFF)
#define SCD4X_CMD_GET_ASC_ENABLED       0x2313U

// Low Power & SCD41 Single-Shot Commands
#define SCD4X_CMD_START_LOW_POWER       0x21ACU // 30-second update interval
#define SCD4X_CMD_GET_DATA_READY        0xE4B8U // Lower 11 bits != 0 -> data ready
#define SCD4X_CMD_PERSIST_SETTINGS      0x3615U // Save offsets/ASC to internal EEPROM (takes 800 ms)
#define SCD4X_CMD_GET_SERIAL_NUMBER     0x3682U // Read 48-bit unique serial number (9 bytes)
#define SCD4X_CMD_PERFORM_SELF_TEST     0x3639U // Malfunction self-test (takes 10 seconds)
#define SCD4X_CMD_FACTORY_RESET         0x3632U // Restore factory EEPROM (takes 1200 ms)
#define SCD4X_CMD_REINIT                0x3646U // Reload settings from EEPROM (takes 20 ms)
#define SCD4X_CMD_MEASURE_SINGLE_SHOT   0x219DU // SCD41 only: On-demand CO2+T+RH (takes 5000 ms)
#define SCD4X_CMD_POWER_DOWN            0x36E0U // SCD41 only: Deep sleep (<5 uA)
#define SCD4X_CMD_WAKE_UP               0x36F6U // SCD41 only: Wake up from sleep (takes 20 ms)

/*** Parameters (Per-Instance State) ***/
typedef struct {
    TWI_Handler* twi;
    uint8_t i2c_addr;
    uint8_t periodic_running;  // 1 when periodic acquisition is active
    uint16_t serial[3];        // 48-bit factory serial number (3 x 16-bit words)

    uint16_t co2_ppm;          // True CO2 concentration in ppm (400 .. 40000)
    float temperature_c;       // Ambient temperature in °C (-10 .. +60 °C)
    float humidity_rh;         // Relative humidity in %RH (0 .. 100 %)
    uint8_t crc_ok;            // 1 if all 3 CRC-8 checks passed on last read
} scd4x_par;

/*** V-Table (Shared in Flash) ***/
typedef const struct {
    void (*start_periodic)(scd4x_par* par);
    void (*start_low_power)(scd4x_par* par);
    void (*stop_periodic)(scd4x_par* par);
    uint8_t (*data_ready)(scd4x_par* par);
    uint8_t (*read)(scd4x_par* par);                           // Read CO2 (ppm), °C & %RH
    void (*set_ambient_pressure)(scd4x_par* par, uint16_t pressure_hpa);
    void (*set_temperature_offset)(scd4x_par* par, float offset_c);
    void (*set_asc)(scd4x_par* par, uint8_t enable);
    uint16_t (*perform_frc)(scd4x_par* par, uint16_t target_co2_ppm); // Outdoor fresh air = 420 ppm
    void (*persist_settings)(scd4x_par* par);
    uint8_t (*read_serial)(scd4x_par* par);
} scd4x_run;

/*** Multi-Instance Handle ***/
typedef struct {
    scd4x_par par;
    scd4x_run* run;
} SCD4X_Handle;

SCD4X_Handle scd4x_enable(uint8_t auto_start_periodic);

#endif
/*** EOF ***/

