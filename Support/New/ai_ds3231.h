/**********************************************************************
    DS3231 (High-Precision TCXO I2C RTC + On-Board AT24C32 EEPROM)
Author:   <sergio.salazar.santos@gmail.com>
License:  GNU General Public License
Hardware: Atmega324A (TWI / I2C)
Date:     10/12/2026
**********************************************************************/
#ifndef _DS3231_H_
	#define _DS3231_H_

/*** Library ***/
#include "atmega324a.h"
#include "atmega324a_twi.h"

/*** Constant & Macro ***/
#define DS3231_I2C_ADDR         0x68 // Fixed 7-bit I2C address for DS3231 RTC
#define AT24C32_I2C_ADDR        0x57 // Default 7-bit I2C address for on-board 4KB EEPROM (A0..A2 high)

// DS3231 Register Map
#define DS3231_REG_SECONDS      0x00
#define DS3231_REG_MINUTES      0x01
#define DS3231_REG_HOURS        0x02
#define DS3231_REG_DAY          0x03 // Day of week (1..7)
#define DS3231_REG_DATE         0x04 // Day of month (1..31)
#define DS3231_REG_MONTH        0x05 // Month (1..12) + Century bit 7
#define DS3231_REG_YEAR         0x06 // Year (00..99)
#define DS3231_REG_A1_SECONDS   0x07
#define DS3231_REG_A1_MINUTES   0x08
#define DS3231_REG_A1_HOURS     0x09
#define DS3231_REG_A1_DAY_DATE  0x0A
#define DS3231_REG_A2_MINUTES   0x0B
#define DS3231_REG_A2_HOURS     0x0C
#define DS3231_REG_A2_DAY_DATE  0x0D
#define DS3231_REG_CONTROL      0x0E
#define DS3231_REG_STATUS       0x0F
#define DS3231_REG_AGING        0x10
#define DS3231_REG_TEMP_MSB     0x11
#define DS3231_REG_TEMP_LSB     0x12

// Square-Wave Output Frequencies (RS2:RS1)
#define DS3231_SQW_1HZ          0x00
#define DS3231_SQW_1024HZ       0x08
#define DS3231_SQW_4096HZ       0x10
#define DS3231_SQW_8192HZ       0x18

// Alarm Wildcard
#define DS3231_ALARM_IGNORE     0xFF

/*** DateTime Structure ***/
typedef struct {
    uint8_t seconds;   // 0..59
    uint8_t minutes;   // 0..59
    uint8_t hours;     // 0..23
    uint8_t weekday;   // 1..7 (1 = Sunday)
    uint8_t day;       // 1..31
    uint8_t month;     // 1..12
    uint16_t year;     // 2000..2199
} DS3231_DateTime;

/*** Parameters (Per-Instance State) ***/
typedef struct {
    uint8_t rtc_addr;
    uint8_t eeprom_addr;
    uint8_t osf_flag;          // 1 if oscillator stopped (battery loss)
    float temperature;         // Latest internal TCXO temperature (°C, 0.25°C step)
    DS3231_DateTime dt;        // Cached latest date/time
    char iso_str[20];          // Formatted "YYYY-MM-DD HH:MM:SS"
} ds3231_par;

/*** V-Table (Shared in Flash) ***/
typedef const struct {
    uint8_t (*is_valid)(ds3231_par* par);
    void (*set_datetime)(ds3231_par* par, const DS3231_DateTime* dt);
    void (*get_datetime)(ds3231_par* par);
    char* (*format_iso)(ds3231_par* par);
    float (*get_temperature)(ds3231_par* par);
    void (*set_sqw)(ds3231_par* par, uint8_t enable, uint8_t freq_bits);
    void (*set_alarm1)(ds3231_par* par, uint8_t sec, uint8_t min, uint8_t hour, uint8_t day_or_date, uint8_t is_weekday, uint8_t int_enable);
    void (*set_alarm2)(ds3231_par* par, uint8_t min, uint8_t hour, uint8_t day_or_date, uint8_t is_weekday, uint8_t int_enable);
    uint8_t (*alarm_flags)(ds3231_par* par);     // Returns bit 0 = A1F, bit 1 = A2F
    void (*alarm_clear)(ds3231_par* par, uint8_t alarm_mask);
    void (*eeprom_write)(ds3231_par* par, uint16_t mem_addr, uint8_t data);
    uint8_t (*eeprom_read)(ds3231_par* par, uint16_t mem_addr);
} ds3231_run;

/*** Multi-Instance Handle ***/
typedef struct {
    ds3231_par par;
    ds3231_run* run;
} DS3231_Handle;

DS3231_Handle ds3231_enable(uint8_t rtc_addr, uint8_t eeprom_addr);

#endif
/*** EOF ***/

