/**********************************************************************
    PCF8574 (8-Bit Quasi-Bidirectional I2C GPIO Expander)
Author:   <sergio.salazar.santos@gmail.com>
License:  GNU General Public License
Hardware: Atmega324A (TWI / I2C)
Date:     10/12/2026
**********************************************************************/
/*** Library ***/
#include "pcf8574.h"

/*** Procedure and Function declaration ***/
static void PCF8574_set_input_mask(PCF8574_Parameter* par, uint8_t mask);
static void PCF8574_writebyte(PCF8574_Parameter* par, uint8_t value);
static uint8_t PCF8574_readbyte(PCF8574_Parameter* par);
static void PCF8574_writebits(PCF8574_Parameter* par, uint8_t bits, uint8_t state);
static uint8_t PCF8574_readbits(PCF8574_Parameter* par, uint8_t bits);
static void PCF8574_togglebits(PCF8574_Parameter* par, uint8_t bits);

/*** Shared V-Table ***/
static PCF8574_Run run_setup = {
    .set_input_mask = PCF8574_set_input_mask,
    .writebyte      = PCF8574_writebyte,
    .readbyte       = PCF8574_readbyte,
    .writebits      = PCF8574_writebits,
    .readbits       = PCF8574_readbits,
    .togglebits     = PCF8574_togglebits
};

/*** Handler ***/
PCF8574_Handle pcf8574_enable(uint8_t pcf8574_id, uint8_t twi_prescaler)
{
    uint8_t addr = (pcf8574_id > 0U && pcf8574_id < 128U) ? pcf8574_id : PCF8574_BASE_ADDRESS;

    twi()->enable(0, twi_prescaler); // 0 = Master mode

    PCF8574_Handle setup_pcf8574 = {
        .par = {
            .twi        = twi(),
            .pcf8574_id = addr,
            .state      = 0xFFU,
            .input_mask = 0x00U
        },
        .run = &run_setup
    };

    PCF8574_writebyte(&setup_pcf8574.par, 0xFFU);
    return setup_pcf8574;
}

/*** Procedure and Function definition ***/
static void PCF8574_set_input_mask(PCF8574_Parameter* par, uint8_t mask)
{
    par->input_mask = mask;
    PCF8574_writebyte(par, (uint8_t)(par->state | mask));
}

static void PCF8574_writebyte(PCF8574_Parameter* par, uint8_t value)
{
    par->state = (uint8_t)(value | par->input_mask); // Keep quasi-bidirectional inputs HIGH

    par->twi->start();
    par->twi->connect(par->pcf8574_id, TWI_WRITE);
    par->twi->master_write(par->state);
    par->twi->stop();
}

static uint8_t PCF8574_readbyte(PCF8574_Parameter* par)
{
    par->twi->start();
    par->twi->connect(par->pcf8574_id, TWI_READ);
    uint8_t data = par->twi->master_read(TWI_NACK);
    par->twi->stop();
    return data;
}

static void PCF8574_writebits(PCF8574_Parameter* par, uint8_t bits, uint8_t state)
{
    if(state) par->state |=  bits;
    else      par->state &= ~bits;

    PCF8574_writebyte(par, par->state);
}

static uint8_t PCF8574_readbits(PCF8574_Parameter* par, uint8_t bits)
{
    return (uint8_t)(PCF8574_readbyte(par) & bits);
}

static void PCF8574_togglebits(PCF8574_Parameter* par, uint8_t bits)
{
    par->state ^= bits;
    PCF8574_writebyte(par, par->state);
}

/*** EOF ***/

