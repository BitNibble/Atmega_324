/**********************************************************************
    PCA9548A / TCA9548A (8-Channel I2C Bus Switch & Multiplexer)
Author:   <sergio.salazar.santos@gmail.com>
License:  GNU General Public License
Hardware: Atmega324A (TWI / I2C)
Date:     10/12/2026
**********************************************************************/
/*** Library ***/
#include "pca9548a.h"

/*** Procedure & Function Declaration ***/
static void PCA9548A_select_channel(pca9548a_par* par, uint8_t ch);
static void PCA9548A_set_mask(pca9548a_par* par, uint8_t mask);
static void PCA9548A_enable_channel(pca9548a_par* par, uint8_t ch);
static void PCA9548A_disable_channel(pca9548a_par* par, uint8_t ch);
static void PCA9548A_disable_all(pca9548a_par* par);
static uint8_t PCA9548A_read_mask(pca9548a_par* par);
static uint8_t PCA9548A_probe_device(pca9548a_par* par, uint8_t ch, uint8_t target_addr);

/*** Shared V-Table ***/
static pca9548a_run run_setup = {
    .select_channel  = PCA9548A_select_channel,
    .set_mask        = PCA9548A_set_mask,
    .enable_channel  = PCA9548A_enable_channel,
    .disable_channel = PCA9548A_disable_channel,
    .disable_all     = PCA9548A_disable_all,
    .read_mask       = PCA9548A_read_mask,
    .probe_device    = PCA9548A_probe_device
};

/*** Constructor ***/
PCA9548A_Handle pca9548a_enable(uint8_t i2c_addr)
{
    uint8_t addr = (i2c_addr >= 0x70U && i2c_addr <= 0x77U) ? i2c_addr : PCA9548A_I2C_ADDR_DEFAULT;

    PCA9548A_Handle setup = {
        .par = {
            .twi          = twi(),
            .i2c_addr     = addr,
            .channel_mask = 0xFFU // Force initial write on disable_all()
        },
        .run = &run_setup
    };

    PCA9548A_disable_all(&setup.par);
    return setup;
}

/*** Procedure & Function Definition ***/
static void PCA9548A_set_mask(pca9548a_par* par, uint8_t mask)
{
    if(par->channel_mask == mask) return; // Skip redundant I2C transaction

    par->channel_mask = mask;
    par->twi->start();
    par->twi->connect(par->i2c_addr, TWI_WRITE);
    par->twi->master_write(par->channel_mask);
    par->twi->stop();
}

static void PCA9548A_select_channel(pca9548a_par* par, uint8_t ch)
{
    if(ch < 8U){
        PCA9548A_set_mask(par, (uint8_t)(1U << ch));
    } else {
        PCA9548A_disable_all(par);
    }
}

static void PCA9548A_enable_channel(pca9548a_par* par, uint8_t ch)
{
    if(ch < 8U){
        PCA9548A_set_mask(par, (uint8_t)(par->channel_mask | (1U << ch)));
    }
}

static void PCA9548A_disable_channel(pca9548a_par* par, uint8_t ch)
{
    if(ch < 8U){
        PCA9548A_set_mask(par, (uint8_t)(par->channel_mask & ~(1U << ch)));
    }
}

static void PCA9548A_disable_all(pca9548a_par* par)
{
    PCA9548A_set_mask(par, PCA9548A_CH_NONE);
}

static uint8_t PCA9548A_read_mask(pca9548a_par* par)
{
    par->twi->start();
    par->twi->connect(par->i2c_addr, TWI_READ);
    uint8_t mask = par->twi->master_read(TWI_NACK);
    par->twi->stop();

    par->channel_mask = mask;
    return mask;
}

static uint8_t PCA9548A_probe_device(pca9548a_par* par, uint8_t ch, uint8_t target_addr)
{
    if(ch >= 8U || target_addr == 0U || target_addr >= 128U) return 0U;

    PCA9548A_select_channel(par, ch);

    par->twi->start();
    par->twi->connect(target_addr, TWI_WRITE);
    uint8_t st = par->twi->status();
    par->twi->stop();

    // 0x18 = SLA+W transmitted, ACK received from slave
    return (st == 0x18U) ? 1U : 0U;
}

/*** EOF ***/

