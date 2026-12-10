/**********************************************************************
    TM1637 (2-Wire 4-Digit / 6-Digit 7-Segment Display & Key Scanner)
Author:   <sergio.salazar.santos@gmail.com>
License:  GNU General Public License
Hardware: Atmega324A
Date:     10/12/2026
**********************************************************************/
#ifndef _TM1637_H_
	#define _TM1637_H_

/*** Library ***/
#include "atmega324a.h"

/*** Constant & Macro ***/
#define TM1637_MAX_DIGITS       6U
#define TM1637_DP_FLAG          0x80U // Bit 7 = Decimal Point / Colon (on Digit 1)

// TM1637 Commands
#define TM1637_CMD_DATA_AUTO    0x40U // Write display data with auto-increment address
#define TM1637_CMD_DATA_FIXED   0x44U // Write display data to fixed digit address
#define TM1637_CMD_READ_KEYS    0x42U // Read 8-bit key scan data
#define TM1637_CMD_ADDR_BASE    0xC0U // Display grid address 0xC0..0xC5
#define TM1637_CMD_DISP_OFF     0x80U // Display OFF
#define TM1637_CMD_DISP_ON      0x88U // Display ON | brightness (0..7)

// Common 7-Segment Glyphs (0gfedcba)
#define TM1637_SEG_BLANK        0x00U
#define TM1637_SEG_MINUS        0x40U
#define TM1637_SEG_DEGREE       0x63U

/*** Parameters (Per-Instance State) ***/
typedef struct {
    Atmega324A_GpioRegister* gpio;
    uint8_t clk_mask;
    uint8_t dio_mask;

    uint8_t num_digits;               // 4 (standard) or 6
    uint8_t brightness;               // 0..7
    uint8_t display_on;               // 1 = ON, 0 = OFF
    uint8_t segments[TM1637_MAX_DIGITS]; // Shadow segment buffer
} tm1637_par;

/*** V-Table (Shared in Flash) ***/
typedef const struct {
    void (*set_brightness)(tm1637_par* par, uint8_t level, uint8_t on);
    void (*clear)(tm1637_par* par);
    void (*flush)(tm1637_par* par);
    void (*set_segments)(tm1637_par* par, const uint8_t* segs, uint8_t len, uint8_t pos);
    void (*set_digit)(tm1637_par* par, uint8_t pos, uint8_t val, uint8_t dp);
    void (*print_int)(tm1637_par* par, int32_t num);
    void (*print_float)(tm1637_par* par, float num, uint8_t decimals);
    void (*print_clock)(tm1637_par* par, uint8_t hours, uint8_t minutes, uint8_t colon_on);
    void (*print_str)(tm1637_par* par, const char* s);
    uint8_t (*read_keys)(tm1637_par* par); // Returns raw 8-bit key scan code (0xFF = none pressed)
} tm1637_run;

/*** Multi-Instance Handle ***/
typedef struct {
    tm1637_par par;
    tm1637_run* run;
} TM1637_Handle;

TM1637_Handle tm1637_enable(
    Atmega324A_GpioRegister* gpio,
    uint8_t clk_bit,
    uint8_t dio_bit,
    uint8_t num_digits,
    uint8_t brightness
);

#endif
/*** EOF ***/

