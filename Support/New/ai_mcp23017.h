/**********************************************************************
    MCP23017 (16-Bit I2C GPIO Expander with Pull-Ups & Interrupts)
Author:   <sergio.salazar.santos@gmail.com>
License:  GNU General Public License
Hardware: Atmega324A (TWI / I2C)
Date:     10/12/2026
**********************************************************************/
#ifndef _MCP23017_H_
	#define _MCP23017_H_

/*** Library ***/
#include "atmega324a.h"
#include "atmega324a_twi.h"

/*** Constant & Macro ***/
// 7-bit I2C Address Range: 0x20 .. 0x27 (A2, A1, A0 pins)
#define MCP23017_I2C_ADDR_DEFAULT 0x20

// Register Addresses (IOCON.BANK = 0 sequential A/B pairs)
#define MCP23017_REG_IODIRA       0x00 // I/O Direction (1 = Input, 0 = Output)
#define MCP23017_REG_IODIRB       0x01
#define MCP23017_REG_IPOLA        0x02 // Input Polarity (1 = Inverted)
#define MCP23017_REG_IPOLB        0x03
#define MCP23017_REG_GPINTENA     0x04 // Interrupt-on-Change Enable
#define MCP23017_REG_GPINTENB     0x05
#define MCP23017_REG_DEFVALA      0x06 // Default Compare Value for Interrupts
#define MCP23017_REG_DEFVALB      0x07
#define MCP23017_REG_INTCONA      0x08 // Interrupt Control (1 = Compare DEFVAL, 0 = Pin Change)
#define MCP23017_REG_INTCONB      0x09
#define MCP23017_REG_IOCONA       0x0A // Configuration Register
#define MCP23017_REG_IOCONB       0x0B
#define MCP23017_REG_GPPUA        0x0C // 100k Internal Pull-Up Enable (1 = Enabled)
#define MCP23017_REG_GPPUB        0x0D
#define MCP23017_REG_INTFA        0x0E // Interrupt Flag Register (Read-Only)
#define MCP23017_REG_INTFB        0x0F
#define MCP23017_REG_INTCAPA      0x10 // Interrupt Captured Value (Clears Interrupt)
#define MCP23017_REG_INTCAPB      0x11
#define MCP23017_REG_GPIOA        0x12 // Port Value Register
#define MCP23017_REG_GPIOB        0x13
#define MCP23017_REG_OLATA        0x14 // Output Latch Register
#define MCP23017_REG_OLATB        0x15

// Pin Directions & Logical Indices (0..7 = GPA0..7, 8..15 = GPB0..7)
#define MCP23017_OUTPUT           0U
#define MCP23017_INPUT            1U

#define MCP23017_GPA0             0U
#define MCP23017_GPA1             1U
#define MCP23017_GPA2             2U
#define MCP23017_GPA3             3U
#define MCP23017_GPA4             4U
#define MCP23017_GPA5             5U
#define MCP23017_GPA6             6U
#define MCP23017_GPA7             7U
#define MCP23017_GPB0             8U
#define MCP23017_GPB1             9U
#define MCP23017_GPB2             10U
#define MCP23017_GPB3             11U
#define MCP23017_GPB4             12U
#define MCP23017_GPB5             13U
#define MCP23017_GPB6             14U
#define MCP23017_GPB7             15U

/*** Parameters (Per-Instance State) ***/
typedef struct {
    TWI_Handler* twi;
    uint8_t i2c_addr;     // 7-bit slave address (0x20..0x27)
    uint16_t iodir;       // Shadow IODIR (1 = Input, 0 = Output)
    uint16_t gppu;        // Shadow Pull-Up enable mask
    uint16_t olat;        // Shadow Output Latch (bits 0..7 = GPA, 8..15 = GPB)
    uint16_t gpio_in;     // Latest read 16-bit GPIO input state
} mcp23017_par;

/*** V-Table (Shared in Flash) ***/
typedef const struct {
    void (*set_dir_port)(mcp23017_par* par, uint16_t dir_mask);      // 1 = Input, 0 = Output
    void (*set_dir_pin)(mcp23017_par* par, uint8_t pin, uint8_t dir);
    void (*set_pullup_port)(mcp23017_par* par, uint16_t pullup_mask);
    void (*set_pullup_pin)(mcp23017_par* par, uint8_t pin, uint8_t enable);
    void (*set_polarity_port)(mcp23017_par* par, uint16_t inv_mask);
    void (*write_port)(mcp23017_par* par, uint16_t value);
    uint16_t (*read_port)(mcp23017_par* par);
    void (*write_porta)(mcp23017_par* par, uint8_t val);
    void (*write_portb)(mcp23017_par* par, uint8_t val);
    uint8_t (*read_porta)(mcp23017_par* par);
    uint8_t (*read_portb)(mcp23017_par* par);
    void (*set_pin)(mcp23017_par* par, uint8_t pin);
    void (*clear_pin)(mcp23017_par* par, uint8_t pin);
    void (*toggle_pin)(mcp23017_par* par, uint8_t pin);
    void (*write_pin)(mcp23017_par* par, uint8_t pin, uint8_t state);
    uint8_t (*read_pin)(mcp23017_par* par, uint8_t pin);
    void (*enable_interrupt)(mcp23017_par* par, uint16_t pin_mask, uint8_t mirror_inta_intb);
    uint16_t (*read_int_flags)(mcp23017_par* par);
    uint16_t (*read_int_capture)(mcp23017_par* par);
} mcp23017_run;

/*** Multi-Instance Handle ***/
typedef struct {
    mcp23017_par par;
    mcp23017_run* run;
} MCP23017_Handle;

MCP23017_Handle mcp23017_enable(uint8_t i2c_addr, uint16_t dir_mask, uint16_t pullup_mask);

#endif
/*** EOF ***/

