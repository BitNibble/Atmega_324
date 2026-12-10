/**********************************************************************
    PCF8563 (I2C Real-Time Clock, Calendar, Alarm & Timer)
Author:   <sergio.salazar.santos@gmail.com>
License:  GNU General Public License
Hardware: Atmega324A (TWI / I2C)
Date:     10/12/2026
**********************************************************************/
#ifndef _PCF8563_H_
	#define _PCF8563_H_

/*** Library ***/
#include "atmega324a.h"
#include "atmega324a_twi.h"

/*** Constant & Macro ***/
#define PCF8563_I2C_ADDR        0x51 // 7-bit I2C slave address (0xA2 write / 0xA3 read)

// Register Map
#define PCF8563_REG_CTRL1       0x00
#define PCF8563_REG_CTRL2       0x01
#define PCF8563_REG_SECONDS     0x02
#define PCF8563_REG_MINUTES     0x03
#define PCF8563_REG_HOURS       0x04
#define PCF8563_REG_DAYS        0x05
#define PCF8563_REG_WEEKDAYS    0x06
#define PCF8563_REG_MONTHS      0x07
#define PCF8563_REG_YEARS       0x08
#define PCF8563_REG_ALARM_MIN   0x09
#define PCF8563_REG_ALARM_HOUR  0x0A
#define PCF8563_REG_ALARM_DAY   0x0B
#define PCF8563_REG_ALARM_WDAY  0x0C
#define PCF8563_REG_CLKOUT      0x0D
#define PCF8563_REG_TIMER_CTRL  0x0E
#define PCF8563_REG_TIMER_VAL   0x0F

// Alarm Wildcard (Pass 0xFF to ignore that field in alarm comparison)
#define PCF8563_ALARM_IGNORE    0xFF

// CLKOUT Frequencies
#define PCF8563_CLKOUT_OFF      0x00
#define PCF8563_CLKOUT_32768HZ  0x80
#define PCF8563_CLKOUT_1024HZ   0x81
#define PCF8563_CLKOUT_32HZ     0x82
#define PCF8563_CLKOUT_1HZ      0x83

// Countdown Timer Source Clocks
#define PCF8563_TMR_OFF         0x00
#define PCF8563_TMR_4096HZ      0x80
#define PCF8563_TMR_64HZ        0x81
#define PCF8563_TMR_1HZ         0x82
#define PCF8563_TMR_1_60HZ      0x83 // 1 tick per minute

/*** DateTime Structure ***/
typedef struct {
    uint8_t seconds;  // 0..59
    uint8_t minutes;  // 0..59
    uint8_t hours;    // 0..23
    uint8_t day;      // 1..31
    uint8_t weekday;  // 0..6 (0 = Sunday)
    uint8_t month;    // 1..12
    uint16_t year;    // 2000..2099
} PCF8563_DateTime;

/*** Parameters (Per-Instance State) ***/
typedef struct {
    uint8_t i2c_addr;
    uint8_t voltage_low;      // 1 if backup battery dropped low (clock integrity compromised)
    PCF8563_DateTime dt;      // Cached latest date/time
    char iso_str[20];         // Formatted "YYYY-MM-DD HH:MM:SS"
} pcf8563_par;

/*** V-Table (Shared in Flash) ***/
typedef const struct {
    void (*start)(pcf8563_par* par);
    void (*stop)(pcf8563_par* par);
    uint8_t (*is_valid)(pcf8563_par* par);
    void (*set_datetime)(pcf8563_par* par, const PCF8563_DateTime* dt);
    void (*get_datetime)(pcf8563_par* par);
    char* (*format_iso)(pcf8563_par* par);
    void (*set_alarm)(pcf8563_par* par, uint8_t min, uint8_t hour, uint8_t day, uint8_t weekday, uint8_t int_enable);
    uint8_t (*alarm_triggered)(pcf8563_par* par);
    void (*alarm_clear)(pcf8563_par* par);
    void (*set_clkout)(pcf8563_par* par, uint8_t freq_mode);
    void (*set_timer)(pcf8563_par* par, uint8_t clk_mode, uint8_t count, uint8_t int_enable);
    uint8_t (*timer_triggered)(pcf8563_par* par);
    void (*timer_clear)(pcf8563_par* par);
} pcf8563_run;

/*** Multi-Instance Handle ***/
typedef struct {
    pcf8563_par par;
    pcf8563_run* run;
} PCF8563_Handle;

PCF8563_Handle pcf8563_enable(uint8_t i2c_addr);

#endif
/*** EOF ***/

