/**********************************************************************
    DS1307 (I2C Real-Time Clock, Square-Wave & 56-Byte Battery NVRAM)
Author:   <sergio.salazar.santos@gmail.com>
License:  GNU General Public License
Hardware: Atmega324A (TWI / I2C)
Date:     10/12/2026
**********************************************************************/
#ifndef _DS1307_H_
	#define _DS1307_H_

/*** Library ***/
#include "atmega324a.h"
#include "atmega324a_twi.h"

/*** Constant & Macro ***/
#define DS1307_I2C_ADDR         0x68 // Fixed 7-bit I2C slave address

// Register Map
#define DS1307_REG_SECONDS      0x00 // Bit 7: CH (Clock Halt: 1 = Stopped, 0 = Running)
#define DS1307_REG_MINUTES      0x01
#define DS1307_REG_HOURS        0x02 // Bit 6: 12/24h mode (0 = 24h)
#define DS1307_REG_DAY          0x03 // Day of week (1..7)
#define DS1307_REG_DATE         0x04 // Day of month (1..31)
#define DS1307_REG_MONTH        0x05 // Month (1..12)
#define DS1307_REG_YEAR         0x06 // Year (00..99)
#define DS1307_REG_CONTROL      0x07 // SQW/OUT control register
#define DS1307_REG_RAM_START    0x08 // 56 bytes of battery-backed SRAM (0x08..0x3F)
#define DS1307_RAM_SIZE         56U

// Square-Wave Output Modes (Control Register 0x07)
#define DS1307_SQW_OFF_LOW      0x00 // OUT = 0, SQWE = 0
#define DS1307_SQW_OFF_HIGH     0x80 // OUT = 1, SQWE = 0
#define DS1307_SQW_1HZ          0x10 // SQWE = 1, RS = 00 (1 Hz)
#define DS1307_SQW_4096HZ       0x11 // SQWE = 1, RS = 01 (4.096 kHz)
#define DS1307_SQW_8192HZ       0x12 // SQWE = 1, RS = 10 (8.192 kHz)
#define DS1307_SQW_32768HZ      0x13 // SQWE = 1, RS = 11 (32.768 kHz)

/*** DateTime Structure ***/
typedef struct {
    uint8_t seconds;   // 0..59
    uint8_t minutes;   // 0..59
    uint8_t hours;     // 0..23
    uint8_t weekday;   // 1..7 (1 = Sunday)
    uint8_t day;       // 1..31
    uint8_t month;     // 1..12
    uint16_t year;     // 2000..2099
} DS1307_DateTime;

/*** Parameters (Per-Instance State) ***/
typedef struct {
    TWI_Handler* twi;
    uint8_t i2c_addr;
    uint8_t halted;            // 1 if Clock Halt (CH) bit was set
    DS1307_DateTime dt;        // Cached latest date/time
    char iso_str[20];          // Formatted "YYYY-MM-DD HH:MM:SS"
} ds1307_par;

/*** V-Table (Shared in Flash) ***/
typedef const struct {
    void (*start)(ds1307_par* par);
    void (*stop)(ds1307_par* par);
    uint8_t (*is_running)(ds1307_par* par);
    void (*set_datetime)(ds1307_par* par, const DS1307_DateTime* dt);
    void (*get_datetime)(ds1307_par* par);
    char* (*format_iso)(ds1307_par* par);
    void (*set_sqw)(ds1307_par* par, uint8_t sqw_mode);
    void (*ram_write)(ds1307_par* par, uint8_t offset, const uint8_t* src, uint8_t len);
    void (*ram_read)(ds1307_par* par, uint8_t offset, uint8_t* dst, uint8_t len);
} ds1307_run;

/*** Multi-Instance Handle ***/
typedef struct {
    ds1307_par par;
    ds1307_run* run;
} DS1307_Handle;

DS1307_Handle ds1307_enable(void);

#endif
/*** EOF ***/

