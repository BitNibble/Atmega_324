/**********************************************************************
    MAX7219 (Cascaded 8x8 LED Matrix & 8-Digit 7-Segment SPI Driver)
Author:   <sergio.salazar.santos@gmail.com>
License:  GNU General Public License
Hardware: Atmega324A (SPI Mode 0)
Date:     10/12/2026
**********************************************************************/
#ifndef _MAX7219_H_
	#define _MAX7219_H_

/*** Library ***/
#include "atmega324a.h"
#include "atmega324a_spi.h"

/*** Constant & Macro ***/
#define MAX7219_MAX_CHIPS       8U // Up to 8 cascaded MAX7219 modules (64 digits or 64x8 matrix)

// MAX7219 Register Addresses
#define MAX7219_REG_NOOP        0x00
#define MAX7219_REG_DIGIT0      0x01 // Row 0 / Digit 0 (rightmost)
#define MAX7219_REG_DIGIT1      0x02
#define MAX7219_REG_DIGIT2      0x03
#define MAX7219_REG_DIGIT3      0x04
#define MAX7219_REG_DIGIT4      0x05
#define MAX7219_REG_DIGIT5      0x06
#define MAX7219_REG_DIGIT6      0x07
#define MAX7219_REG_DIGIT7      0x08 // Row 7 / Digit 7 (leftmost)
#define MAX7219_REG_DECODE_MODE 0x09
#define MAX7219_REG_INTENSITY   0x0A // 0x00 (min) .. 0x0F (max)
#define MAX7219_REG_SCAN_LIMIT  0x0B // 0x00 (1 digit) .. 0x07 (all 8 digits/rows)
#define MAX7219_REG_SHUTDOWN    0x0C // 0x00 = Shutdown, 0x01 = Normal Operation
#define MAX7219_REG_DISP_TEST   0x0F // 0x00 = Normal, 0x01 = All LEDs ON

// Decode Modes
#define MAX7219_DECODE_NONE     0x00 // Raw bit-mapped LEDs (8x8 Matrix or custom segments)
#define MAX7219_DECODE_ALL_BCD  0xFF // Hardware Code-B BCD decoder on all 8 digits

// Code-B Special Characters (when DECODE_ALL_BCD is active)
#define MAX7219_CHAR_MINUS      0x0A
#define MAX7219_CHAR_E          0x0B
#define MAX7219_CHAR_H          0x0C
#define MAX7219_CHAR_L          0x0D
#define MAX7219_CHAR_P          0x0E
#define MAX7219_CHAR_BLANK      0x0F
#define MAX7219_DP_FLAG         0x80 // OR with digit value to turn on Decimal Point

/*** Parameters (Per-Instance State) ***/
typedef struct {
    SPI_Handler* spi;
    Atmega324A_GpioRegister* cs_gpio;
    uint8_t cs_mask;

    uint8_t num_chips;                  // Number of daisy-chained MAX7219 ICs (1..8)
    uint8_t decode_mode;                // MAX7219_DECODE_NONE or MAX7219_DECODE_ALL_BCD
    uint8_t intensity;                  // Current brightness (0..15)
    uint8_t fb[MAX7219_MAX_CHIPS][8];   // Shadow framebuffer [chip][row/digit 0..7]
} max7219_par;

/*** V-Table (Shared in Flash) ***/
typedef const struct {
    void (*write_all)(max7219_par* par, uint8_t reg, uint8_t data);
    void (*write_chip)(max7219_par* par, uint8_t chip, uint8_t reg, uint8_t data);
    void (*set_intensity)(max7219_par* par, uint8_t level);      // 0..15 brightness
    void (*set_decode_mode)(max7219_par* par, uint8_t mode);
    void (*shutdown)(max7219_par* par, uint8_t sleep);           // 1 = sleep, 0 = normal
    void (*display_test)(max7219_par* par, uint8_t enable);
    void (*clear)(max7219_par* par);
    void (*flush)(max7219_par* par);                             // Push full shadow framebuffer to hardware

    // 8x8 Dot-Matrix Helpers (DECODE_NONE)
    void (*set_pixel)(max7219_par* par, uint8_t x, uint8_t y, uint8_t on);
    void (*set_row)(max7219_par* par, uint8_t chip, uint8_t row, uint8_t bits);
    void (*write_matrix)(max7219_par* par, uint8_t chip, const uint8_t rows[8]);

    // 8-Digit 7-Segment Helpers (DECODE_ALL_BCD)
    void (*set_digit)(max7219_par* par, uint8_t chip, uint8_t digit, uint8_t val, uint8_t dp);
    void (*print_int)(max7219_par* par, uint8_t chip, int32_t num);
} max7219_run;

/*** Multi-Instance Handle ***/
typedef struct {
    max7219_par par;
    max7219_run* run;
} MAX7219_Handle;

MAX7219_Handle max7219_enable(
    Atmega324A_GpioRegister* cs_gpio,
    uint8_t cs_bit,
    uint8_t num_chips,
    uint8_t decode_mode,
    uint8_t intensity
);

#endif
/*** EOF ***/

