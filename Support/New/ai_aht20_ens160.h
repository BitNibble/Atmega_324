/**********************************************************************
    AHT20 + ENS160 (Digital Temp/Humidity + Air Quality eCO2/TVOC)
Author:   <sergio.salazar.santos@gmail.com>
License:  GNU General Public License
Hardware: Atmega324A (TWI / I2C)
Date:     10/12/2026
**********************************************************************/
#ifndef _AHT20_ENS160_H_
	#define _AHT20_ENS160_H_

/*** Library ***/
#include "atmega324a.h"
#include "atmega324a_twi.h"

/*** Constant & Macro ***/
// 7-bit I2C Slave Addresses
#define AHT20_I2C_ADDR            0x38 // Fixed address for AHT10 / AHT20 / AHT30
#define ENS160_I2C_ADDR_HIGH      0x53 // Default on most ENS160+AHT20 combo boards (ADDR=1)
#define ENS160_I2C_ADDR_LOW       0x52 // Alternate address (ADDR=0)

// AHT20 Commands
#define AHT20_CMD_INIT            0xBE
#define AHT20_CMD_TRIGGER         0xAC
#define AHT20_CMD_SOFT_RESET      0xBA

// ENS160 Register Map
#define ENS160_REG_PART_ID        0x00 // Returns 0x0160
#define ENS160_REG_OPMODE         0x10
#define ENS160_REG_TEMP_IN        0x13 // 2 bytes: (Temp_K * 64)
#define ENS160_REG_RH_IN          0x15 // 2 bytes: (RH_% * 512)
#define ENS160_REG_DATA_STATUS    0x20
#define ENS160_REG_DATA_AQI       0x21 // 1..5 (1=Excellent, 2=Good, 3=Moderate, 4=Poor, 5=Unhealthy)
#define ENS160_REG_DATA_TVOC      0x22 // 2 bytes: TVOC in ppb (0..65000)
#define ENS160_REG_DATA_ECO2      0x24 // 2 bytes: eCO2 in ppm (400..65000)

// ENS160 Operating Modes
#define ENS160_OPMODE_DEEP_SLEEP  0x00
#define ENS160_OPMODE_IDLE        0x01
#define ENS160_OPMODE_STANDARD    0x02 // Standard 1-second gas sensing mode
#define ENS160_OPMODE_RESET       0xF0

// ENS160 Validity Flags (DATA_STATUS bits [3:2])
#define ENS160_VALID_NORMAL       0U   // Normal operation
#define ENS160_VALID_WARMUP       1U   // Warm-up phase (~3 minutes after power-on)
#define ENS160_VALID_STARTUP      2U   // Initial start-up phase (~1 hour for new sensor)
#define ENS160_VALID_INVALID      3U   // Invalid / no output yet

/*** Combined Environmental & Air Quality Data ***/
typedef struct {
    float temperature_c;     // Ambient temperature (°C) from AHT20
    float humidity_rh;       // Relative humidity (%RH) from AHT20
    uint8_t aqi;             // UBA Air Quality Index (1 = Excellent .. 5 = Unhealthy)
    uint16_t tvoc_ppb;       // Total Volatile Organic Compounds (ppb)
    uint16_t eco2_ppm;       // Equivalent CO2 (ppm, 400..65000)
    uint8_t validity;        // ENS160 validity flag (0 = Normal, 1 = Warmup, 2 = Startup)
    uint8_t aht_crc_ok;      // 1 if AHT20 CRC-8 check passed
} AHT20_ENS160_Data;

/*** Parameters (Per-Instance State) ***/
typedef struct {
    TWI_Handler* twi;
    uint8_t aht_addr;
    uint8_t ens_addr;
    uint16_t ens_part_id;
    AHT20_ENS160_Data data;
} aht20_ens160_par;

/*** V-Table (Shared in Flash) ***/
typedef const struct {
    uint8_t (*read_aht20)(aht20_ens160_par* par);
    void (*compensate_ens160)(aht20_ens160_par* par, float temp_c, float rh);
    uint8_t (*read_ens160)(aht20_ens160_par* par);
    void (*read_all)(aht20_ens160_par* par); // Reads AHT20 -> compensates ENS160 -> reads AQI/TVOC/eCO2
    void (*set_mode)(aht20_ens160_par* par, uint8_t opmode);
} aht20_ens160_run;

/*** Multi-Instance Handle ***/
typedef struct {
    aht20_ens160_par par;
    aht20_ens160_run* run;
} AHT20_ENS160_Handle;

AHT20_ENS160_Handle aht20_ens160_enable(uint8_t ens_addr);

#endif
/*** EOF ***/

