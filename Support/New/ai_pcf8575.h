/**********************************************************************
    PCF8575 (16-Bit Quasi-Bidirectional I2C GPIO Expander)
Author:   <sergio.salazar.santos@gmail.com>
License:  GNU General Public License
Hardware: Atmega324A (TWI / I2C)
Date:     10/12/2026
**********************************************************************/
#ifndef _PCF8575_H_
	#define _PCF8575_H_

/*** Library ***/
#include "atmega324a.h"
#include "atmega324a_twi.h"

/*** Constant & Macro ***/
// 7-bit I2C Address Range: 0x20 .. 0x27 (A2, A1, A0 pins)
#define PCF8575_I2C_ADDR_DEFAULT 0x20

// Logical Pin Indices (0..15)
#define PCF8575_P00 0
#define PCF8575_P01 1
#define PCF8575_P02 2
#define PCF8575_P03 3
#define PCF8575_P04 4
#define PCF8575_P05 5
#define PCF8575_P06 6
#define PCF8575_P07 7
#define PCF8575_P10 8
#define PCF8575_P11 9
#define PCF8575_P12 10
#define PCF8575_P13 11
#define PCF8575_P14 12
#define PCF8575_P15 13
#define PCF8575_P16 14
#define PCF8575_P17 15

/*** Parameters (Per-Instance State) ***/
typedef struct {
    uint8_t i2c_addr;       // 7-bit slave address (0x20..0x27)
    uint16_t out_latch;     // Shadow 16-bit output latch state
    uint16_t in_state;      // Last 16-bit read pin levels
    uint16_t input_mask;    // Bits set to 1 are protected as inputs (kept HIGH)
} pcf8575_par;

/*** V-Table (Shared in Flash) ***/
typedef const struct {
    void (*set_input_mask)(pcf8575_par* par, uint16_t mask);
    void (*write_port)(pcf8575_par* par, uint16_t value);
    uint16_t (*read_port)(pcf8575_par* par);
    void (*write_low_byte)(pcf8575_par* par, uint8_t val);
    void (*write_high_byte)(pcf8575_par* par, uint8_t val);
    uint8_t (*read_low_byte)(pcf8575_par* par);
    uint8_t (*read_high_byte)(pcf8575_par* par);
    void (*set_pin)(pcf8575_par* par, uint8_t pin);
    void (*clear_pin)(pcf8575_par* par, uint8_t pin);
    void (*toggle_pin)(pcf8575_par* par, uint8_t pin);
    void (*write_pin)(pcf8575_par* par, uint8_t pin, uint8_t state);
    uint8_t (*read_pin)(pcf8575_par* par, uint8_t pin);
} pcf8575_run;

/*** Multi-Instance Handle ***/
typedef struct {
    pcf8575_par par;
    pcf8575_run* run;
} PCF8575_Handle;

PCF8575_Handle pcf8575_enable(uint8_t i2c_addr, uint16_t initial_state, uint16_t input_mask);

#endif
/*** EOF ***/

