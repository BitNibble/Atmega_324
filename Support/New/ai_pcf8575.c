/**********************************************************************
    PCF8575 (16-Bit Quasi-Bidirectional I2C GPIO Expander)
Author:   <sergio.salazar.santos@gmail.com>
License:  GNU General Public License
Hardware: Atmega324A (TWI / I2C)
Date:     10/12/2026
**********************************************************************/
/*** Library ***/
#include "pcf8575.h"

/*** Procedure & Function Declaration ***/
static void PCF8575_set_input_mask(pcf8575_par* par, uint16_t mask);
static void PCF8575_write_port(pcf8575_par* par, uint16_t value);
static uint16_t PCF8575_read_port(pcf8575_par* par);
static void PCF8575_write_low_byte(pcf8575_par* par, uint8_t val);
static void PCF8575_write_high_byte(pcf8575_par* par, uint8_t val);
static uint8_t PCF8575_read_low_byte(pcf8575_par* par);
static uint8_t PCF8575_read_high_byte(pcf8575_par* par);
static void PCF8575_set_pin(pcf8575_par* par, uint8_t pin);
static void PCF8575_clear_pin(pcf8575_par* par, uint8_t pin);
static void PCF8575_toggle_pin(pcf8575_par* par, uint8_t pin);
static void PCF8575_write_pin(pcf8575_par* par, uint8_t pin, uint8_t state);
static uint8_t PCF8575_read_pin(pcf8575_par* par, uint8_t pin);

/*** Shared V-Table ***/
static pcf8575_run run_setup = {
    .set_input_mask  = PCF8575_set_input_mask,
    .write_port      = PCF8575_write_port,
    .read_port       = PCF8575_read_port,
    .write_low_byte  = PCF8575_write_low_byte,
    .write_high_byte = PCF8575_write_high_byte,
    .read_low_byte   = PCF8575_read_low_byte,
    .read_high_byte  = PCF8575_read_high_byte,
    .set_pin         = PCF8575_set_pin,
    .clear_pin       = PCF8575_clear_pin,
    .toggle_pin      = PCF8575_toggle_pin,
    .write_pin       = PCF8575_write_pin,
    .read_pin        = PCF8575_read_pin
};

/*** Constructor ***/
PCF8575_Handle pcf8575_enable(uint8_t i2c_addr, uint16_t initial_state, uint16_t input_mask)
{
    uint8_t addr = (i2c_addr >= 0x20U && i2c_addr <= 0x27U) ? i2c_addr : PCF8575_I2C_ADDR_DEFAULT;

    PCF8575_Handle setup = {
        .par = {
            .i2c_addr   = addr,
            .out_latch  = (uint16_t)(initial_state | input_mask),
            .in_state   = 0xFFFFU,
            .input_mask = input_mask
        },
        .run = &run_setup
    };

    PCF8575_write_port(&setup.par, setup.par.out_latch);
    (void)PCF8575_read_port(&setup.par);
    return setup;
}

/*** Procedure & Function Definition ***/
static void PCF8575_set_input_mask(pcf8575_par* par, uint16_t mask)
{
    par->input_mask = mask;
    PCF8575_write_port(par, (uint16_t)(par->out_latch | mask));
}

static void PCF8575_write_port(pcf8575_par* par, uint16_t value)
{
    // Keep quasi-bidirectional input pins forced HIGH (1) so external signals can pull them LOW
    par->out_latch = (uint16_t)(value | par->input_mask);

    twi()->start();
    twi()->connect(par->i2c_addr, TWI_WRITE);
    twi()->master_write((uint8_t)(par->out_latch & 0xFFU)); // P00..P07 first
    twi()->master_write((uint8_t)(par->out_latch >> 8));    // P10..P17 second
    twi()->stop();
}

static uint16_t PCF8575_read_port(pcf8575_par* par)
{
    twi()->start();
    twi()->connect(par->i2c_addr, TWI_READ);
    uint8_t low  = twi()->master_read(TWI_ACK);  // P00..P07
    uint8_t high = twi()->master_read(TWI_NACK); // P10..P17
    twi()->stop();

    par->in_state = ((uint16_t)high << 8) | low;
    return par->in_state;
}

static void PCF8575_write_low_byte(pcf8575_par* par, uint8_t val)
{
    PCF8575_write_port(par, (uint16_t)((par->out_latch & 0xFF00U) | val));
}

static void PCF8575_write_high_byte(pcf8575_par* par, uint8_t val)
{
    PCF8575_write_port(par, (uint16_t)((par->out_latch & 0x00FFU) | ((uint16_t)val << 8)));
}

static uint8_t PCF8575_read_low_byte(pcf8575_par* par)
{
    return (uint8_t)(PCF8575_read_port(par) & 0xFFU);
}

static uint8_t PCF8575_read_high_byte(pcf8575_par* par)
{
    return (uint8_t)(PCF8575_read_port(par) >> 8);
}

static void PCF8575_set_pin(pcf8575_par* par, uint8_t pin)
{
    if(pin < 16U){
        PCF8575_write_port(par, (uint16_t)(par->out_latch | (1U << pin)));
    }
}

static void PCF8575_clear_pin(pcf8575_par* par, uint8_t pin)
{
    if(pin < 16U){
        PCF8575_write_port(par, (uint16_t)(par->out_latch & ~(1U << pin)));
    }
}

static void PCF8575_toggle_pin(pcf8575_par* par, uint8_t pin)
{
    if(pin < 16U){
        PCF8575_write_port(par, (uint16_t)(par->out_latch ^ (1U << pin)));
    }
}

static void PCF8575_write_pin(pcf8575_par* par, uint8_t pin, uint8_t state)
{
    if(state) PCF8575_set_pin(par, pin);
    else      PCF8575_clear_pin(par, pin);
}

static uint8_t PCF8575_read_pin(pcf8575_par* par, uint8_t pin)
{
    if(pin >= 16U) return 0U;
    uint16_t port_val = PCF8575_read_port(par);
    return (port_val & (1U << pin)) ? 1U : 0U;
}

/*** EOF ***/

