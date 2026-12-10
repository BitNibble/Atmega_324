/**********************************************************************
    MCP23017 (16-Bit I2C GPIO Expander with Pull-Ups & Interrupts)
Author:   <sergio.salazar.santos@gmail.com>
License:  GNU General Public License
Hardware: Atmega324A (TWI / I2C)
Date:     10/12/2026
**********************************************************************/
/*** Library ***/
#include "mcp23017.h"

/*** Procedure & Function Declaration ***/
static void MCP23017_set_dir_port(mcp23017_par* par, uint16_t dir_mask);
static void MCP23017_set_dir_pin(mcp23017_par* par, uint8_t pin, uint8_t dir);
static void MCP23017_set_pullup_port(mcp23017_par* par, uint16_t pullup_mask);
static void MCP23017_set_pullup_pin(mcp23017_par* par, uint8_t pin, uint8_t enable);
static void MCP23017_set_polarity_port(mcp23017_par* par, uint16_t inv_mask);
static void MCP23017_write_port(mcp23017_par* par, uint16_t value);
static uint16_t MCP23017_read_port(mcp23017_par* par);
static void MCP23017_write_porta(mcp23017_par* par, uint8_t val);
static void MCP23017_write_portb(mcp23017_par* par, uint8_t val);
static uint8_t MCP23017_read_porta(mcp23017_par* par);
static uint8_t MCP23017_read_portb(mcp23017_par* par);
static void MCP23017_set_pin(mcp23017_par* par, uint8_t pin);
static void MCP23017_clear_pin(mcp23017_par* par, uint8_t pin);
static void MCP23017_toggle_pin(mcp23017_par* par, uint8_t pin);
static void MCP23017_write_pin(mcp23017_par* par, uint8_t pin, uint8_t state);
static uint8_t MCP23017_read_pin(mcp23017_par* par, uint8_t pin);
static void MCP23017_enable_interrupt(mcp23017_par* par, uint16_t pin_mask, uint8_t mirror_inta_intb);
static uint16_t MCP23017_read_int_flags(mcp23017_par* par);
static uint16_t MCP23017_read_int_capture(mcp23017_par* par);

/*** Shared V-Table ***/
static mcp23017_run run_setup = {
    .set_dir_port      = MCP23017_set_dir_port,
    .set_dir_pin       = MCP23017_set_dir_pin,
    .set_pullup_port   = MCP23017_set_pullup_port,
    .set_pullup_pin    = MCP23017_set_pullup_pin,
    .set_polarity_port = MCP23017_set_polarity_port,
    .write_port        = MCP23017_write_port,
    .read_port         = MCP23017_read_port,
    .write_porta       = MCP23017_write_porta,
    .write_portb       = MCP23017_write_portb,
    .read_porta        = MCP23017_read_porta,
    .read_portb        = MCP23017_read_portb,
    .set_pin           = MCP23017_set_pin,
    .clear_pin         = MCP23017_clear_pin,
    .toggle_pin        = MCP23017_toggle_pin,
    .write_pin         = MCP23017_write_pin,
    .read_pin          = MCP23017_read_pin,
    .enable_interrupt  = MCP23017_enable_interrupt,
    .read_int_flags    = MCP23017_read_int_flags,
    .read_int_capture  = MCP23017_read_int_capture
};

/*** Internal I2C 8-Bit & 16-Bit Register Helpers ***/
static void MCP23017_write_reg8(TWI_Handler* bus, uint8_t addr, uint8_t reg, uint8_t val)
{
    bus->start();
    bus->connect(addr, TWI_WRITE);
    bus->master_write(reg);
    bus->master_write(val);
    bus->stop();
}

static void MCP23017_write_reg16(TWI_Handler* bus, uint8_t addr, uint8_t reg_a, uint16_t val)
{
    bus->start();
    bus->connect(addr, TWI_WRITE);
    bus->master_write(reg_a);
    bus->master_write((uint8_t)(val & 0xFFU)); // Port A register
    bus->master_write((uint8_t)(val >> 8));    // Port B register (auto-increment)
    bus->stop();
}

static uint16_t MCP23017_read_reg16(TWI_Handler* bus, uint8_t addr, uint8_t reg_a)
{
    bus->start();
    bus->connect(addr, TWI_WRITE);
    bus->master_write(reg_a);
    bus->start();
    bus->connect(addr, TWI_READ);
    uint8_t low  = bus->master_read(TWI_ACK);  // Port A
    uint8_t high = bus->master_read(TWI_NACK); // Port B
    bus->stop();
    return ((uint16_t)high << 8) | low;
}

/*** Constructor ***/
MCP23017_Handle mcp23017_enable(uint8_t i2c_addr, uint16_t dir_mask, uint16_t pullup_mask)
{
    uint8_t addr = (i2c_addr >= 0x20U && i2c_addr <= 0x27U) ? i2c_addr : MCP23017_I2C_ADDR_DEFAULT;
    TWI_Handler* bus = twi();

    // Ensure BANK = 0 (sequential A/B register pairs), SEQOP = 0 (auto-increment enabled)
    MCP23017_write_reg8(bus, addr, MCP23017_REG_IOCONA, 0x00U);

    MCP23017_Handle setup = {
        .par = {
            .twi      = bus,
            .i2c_addr = addr,
            .iodir    = dir_mask,
            .gppu     = pullup_mask,
            .olat     = 0x0000U,
            .gpio_in  = 0x0000U
        },
        .run = &run_setup
    };

    MCP23017_write_port(&setup.par, 0x0000U);
    MCP23017_set_pullup_port(&setup.par, pullup_mask);
    MCP23017_set_dir_port(&setup.par, dir_mask);
    (void)MCP23017_read_port(&setup.par);

    return setup;
}

/*** Procedure & Function Definition ***/
static void MCP23017_set_dir_port(mcp23017_par* par, uint16_t dir_mask)
{
    par->iodir = dir_mask;
    MCP23017_write_reg16(par->twi, par->i2c_addr, MCP23017_REG_IODIRA, par->iodir);
}

static void MCP23017_set_dir_pin(mcp23017_par* par, uint8_t pin, uint8_t dir)
{
    if(pin < 16U){
        if(dir == MCP23017_INPUT) par->iodir |=  (uint16_t)(1U << pin);
        else                      par->iodir &= (uint16_t)~(1U << pin);
        MCP23017_set_dir_port(par, par->iodir);
    }
}

static void MCP23017_set_pullup_port(mcp23017_par* par, uint16_t pullup_mask)
{
    par->gppu = pullup_mask;
    MCP23017_write_reg16(par->twi, par->i2c_addr, MCP23017_REG_GPPUA, par->gppu);
}

static void MCP23017_set_pullup_pin(mcp23017_par* par, uint8_t pin, uint8_t enable)
{
    if(pin < 16U){
        if(enable) par->gppu |=  (uint16_t)(1U << pin);
        else       par->gppu &= (uint16_t)~(1U << pin);
        MCP23017_set_pullup_port(par, par->gppu);
    }
}

static void MCP23017_set_polarity_port(mcp23017_par* par, uint16_t inv_mask)
{
    MCP23017_write_reg16(par->twi, par->i2c_addr, MCP23017_REG_IPOLA, inv_mask);
}

static void MCP23017_write_port(mcp23017_par* par, uint16_t value)
{
    par->olat = value;
    MCP23017_write_reg16(par->twi, par->i2c_addr, MCP23017_REG_OLATA, par->olat);
}

static uint16_t MCP23017_read_port(mcp23017_par* par)
{
    par->gpio_in = MCP23017_read_reg16(par->twi, par->i2c_addr, MCP23017_REG_GPIOA);
    return par->gpio_in;
}

static void MCP23017_write_porta(mcp23017_par* par, uint8_t val)
{
    par->olat = (uint16_t)((par->olat & 0xFF00U) | val);
    MCP23017_write_reg8(par->twi, par->i2c_addr, MCP23017_REG_OLATA, val);
}

static void MCP23017_write_portb(mcp23017_par* par, uint8_t val)
{
    par->olat = (uint16_t)((par->olat & 0x00FFU) | ((uint16_t)val << 8));
    MCP23017_write_reg8(par->twi, par->i2c_addr, MCP23017_REG_OLATB, val);
}

static uint8_t MCP23017_read_porta(mcp23017_par* par)
{
    uint16_t val = MCP23017_read_port(par);
    return (uint8_t)(val & 0xFFU);
}

static uint8_t MCP23017_read_portb(mcp23017_par* par)
{
    uint16_t val = MCP23017_read_port(par);
    return (uint8_t)(val >> 8);
}

static void MCP23017_set_pin(mcp23017_par* par, uint8_t pin)
{
    if(pin < 16U){
        MCP23017_write_port(par, (uint16_t)(par->olat | (1U << pin)));
    }
}

static void MCP23017_clear_pin(mcp23017_par* par, uint8_t pin)
{
    if(pin < 16U){
        MCP23017_write_port(par, (uint16_t)(par->olat & ~(1U << pin)));
    }
}

static void MCP23017_toggle_pin(mcp23017_par* par, uint8_t pin)
{
    if(pin < 16U){
        MCP23017_write_port(par, (uint16_t)(par->olat ^ (1U << pin)));
    }
}

static void MCP23017_write_pin(mcp23017_par* par, uint8_t pin, uint8_t state)
{
    if(state) MCP23017_set_pin(par, pin);
    else      MCP23017_clear_pin(par, pin);
}

static uint8_t MCP23017_read_pin(mcp23017_par* par, uint8_t pin)
{
    if(pin >= 16U) return 0U;
    return (MCP23017_read_port(par) & (1U << pin)) ? 1U : 0U;
}

static void MCP23017_enable_interrupt(mcp23017_par* par, uint16_t pin_mask, uint8_t mirror_inta_intb)
{
    uint8_t iocon = mirror_inta_intb ? (1U << 6) : 0x00U; // MIRROR = bit 6 of IOCON
    MCP23017_write_reg8(par->twi, par->i2c_addr, MCP23017_REG_IOCONA, iocon);
    MCP23017_write_reg16(par->twi, par->i2c_addr, MCP23017_REG_INTCONA, 0x0000U); // Interrupt on any change
    MCP23017_write_reg16(par->twi, par->i2c_addr, MCP23017_REG_GPINTENA, pin_mask);
    (void)MCP23017_read_int_capture(par); // Clear any initial pending interrupt
}

static uint16_t MCP23017_read_int_flags(mcp23017_par* par)
{
    return MCP23017_read_reg16(par->twi, par->i2c_addr, MCP23017_REG_INTFA);
}

static uint16_t MCP23017_read_int_capture(mcp23017_par* par)
{
    return MCP23017_read_reg16(par->twi, par->i2c_addr, MCP23017_REG_INTCAPA);
}

/*** EOF ***/

