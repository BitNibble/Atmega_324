/**********************************************************************
    BH1750 / BH1750FVI (Digital Ambient Light Lux I2C Sensor)
Author:   <sergio.salazar.santos@gmail.com>
License:  GNU General Public License
Hardware: Atmega324A (TWI / I2C)
Date:     10/12/2026
**********************************************************************/
/*** Library ***/
#include "bh1750.h"

/*** Procedure & Function Declaration ***/
static void BH1750_power_on(bh1750_par* par);
static void BH1750_power_down(bh1750_par* par);
static void BH1750_reset(bh1750_par* par);
static void BH1750_set_mode(bh1750_par* par, uint8_t mode);
static void BH1750_set_sensitivity(bh1750_par* par, uint8_t mtreg);
static float BH1750_read_lux(bh1750_par* par);

/*** Shared V-Table ***/
static bh1750_run run_setup = {
    .power_on        = BH1750_power_on,
    .power_down      = BH1750_power_down,
    .reset           = BH1750_reset,
    .set_mode        = BH1750_set_mode,
    .set_sensitivity = BH1750_set_sensitivity,
    .read_lux        = BH1750_read_lux
};

/*** Internal Opcode Helper ***/
static void BH1750_send_cmd(bh1750_par* par, uint8_t cmd)
{
    par->twi->start();
    par->twi->connect(par->i2c_addr, TWI_WRITE);
    par->twi->master_write(cmd);
    par->twi->stop();
}

/*** Constructor ***/
BH1750_Handle bh1750_enable(uint8_t i2c_addr, uint8_t mode)
{
    uint8_t addr = (i2c_addr == BH1750_I2C_ADDR_HIGH) ? BH1750_I2C_ADDR_HIGH : BH1750_I2C_ADDR_LOW;

    BH1750_Handle setup = {
        .par = {
            .twi      = twi(),
            .i2c_addr = addr,
            .mode     = mode ? mode : BH1750_CONT_HIGH_RES,
            .mtreg    = BH1750_MTREG_DEFAULT,
            .raw      = 0U,
            .lux      = 0.0f
        },
        .run = &run_setup
    };

    BH1750_power_on(&setup.par);
    BH1750_reset(&setup.par);
    BH1750_set_mode(&setup.par, setup.par.mode);

    return setup;
}

/*** Procedure & Function Definition ***/
static void BH1750_power_on(bh1750_par* par)
{
    BH1750_send_cmd(par, BH1750_CMD_POWER_ON);
}

static void BH1750_power_down(bh1750_par* par)
{
    BH1750_send_cmd(par, BH1750_CMD_POWER_DOWN);
}

static void BH1750_reset(bh1750_par* par)
{
    BH1750_power_on(par);
    BH1750_send_cmd(par, BH1750_CMD_RESET);
}

static void BH1750_set_mode(bh1750_par* par, uint8_t mode)
{
    par->mode = mode;
    BH1750_send_cmd(par, par->mode);

    // Wait for initial conversion if continuous mode is started
    if(mode == BH1750_CONT_LOW_RES){
        _delay_ms(20);
    } else if(mode == BH1750_CONT_HIGH_RES || mode == BH1750_CONT_HIGH_RES2){
        _delay_ms(130);
    }
}

static void BH1750_set_sensitivity(bh1750_par* par, uint8_t mtreg)
{
    if(mtreg < 31U)  mtreg = 31U;
    if(mtreg > 254U) mtreg = 254U;
    par->mtreg = mtreg;

    // High bits [7:5] encoded as 01000_MT[7:5]; Low bits [4:0] as 011_MT[4:0]
    BH1750_send_cmd(par, (uint8_t)(0x40U | (mtreg >> 5)));
    BH1750_send_cmd(par, (uint8_t)(0x60U | (mtreg & 0x1FU)));
    BH1750_set_mode(par, par->mode);
}

static float BH1750_read_lux(bh1750_par* par)
{
    // If One-Time mode is selected, trigger conversion and wait for completion
    if(par->mode == BH1750_ONE_TIME_LOW_RES){
        BH1750_send_cmd(par, par->mode);
        _delay_ms(20);
    } else if(par->mode == BH1750_ONE_TIME_HIGH_RES || par->mode == BH1750_ONE_TIME_HIGH_RES2){
        BH1750_send_cmd(par, par->mode);
        _delay_ms(130);
    }

    par->twi->start();
    par->twi->connect(par->i2c_addr, TWI_READ);
    uint8_t msb = par->twi->master_read(TWI_ACK);
    uint8_t lsb = par->twi->master_read(TWI_NACK);
    par->twi->stop();

    par->raw = ((uint16_t)msb << 8) | lsb;

    float lux = ((float)par->raw / 1.2f) * ((float)BH1750_MTREG_DEFAULT / (float)par->mtreg);
    if(par->mode == BH1750_CONT_HIGH_RES2 || par->mode == BH1750_ONE_TIME_HIGH_RES2){
        lux *= 0.5f; // High-Res Mode 2 has 0.5 lx resolution
    }

    par->lux = lux;
    return par->lux;
}

/*** EOF ***/

