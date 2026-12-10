/**********************************************************************
    PCF8575 (16-Bit Quasi-Bidirectional I2C GPIO Expander)
Author:   <sergio.salazar.santos@gmail.com>
License:  GNU General Public License
Hardware: Atmega324A (TWI / I2C)
Date:     10/12/2026
**********************************************************************/
/*** Library ***/
#include "pcf8575.h"

/*** Procedure and Function declaration ***/
static void PCF8575_set_input_mask(PCF8575_Parameter* par, uint16_t mask);
static void PCF8575_writehbits(PCF8575_Parameter* par, uint16_t hbits, uint8_t state);
static uint16_t PCF8575_readhbits(PCF8575_Parameter* par, uint16_t hbits);

/*** Shared V-Table ***/
static PCF8575_Run run_setup = {
    .set_input_mask = PCF8575_set_input_mask,
    .writehbits     = PCF8575_writehbits,
    .readhbits      = PCF8575_readhbits
};

/*** Handler ***/
PCF8575_Handler pcf8575_enable(uint8_t pcf8575_id, uint8_t twi_prescaler)
{
    uint8_t addr = (pcf8575_id >= 0x20U && pcf8575_id <= 0x27U) ? pcf8575_id : PCF8575_BASE_ADDRESS;

    twi()->enable(0, twi_prescaler); // 0 = Master mode (avoids colliding with PCF8575 address!)

    PCF8575_Handler setup_pcf8575 = {
        .par = {
            .twi        = twi(),
            .pcf8575_id = addr,
            .state      = 0xFFFFU,
            .input_mask = 0x0000U
        },
        .run = &run_setup
    };

    PCF8575_writehbits(&setup_pcf8575.par, 0xFFFFU, HIGH);
    return setup_pcf8575;
}

/*** Procedure and Function definition ***/
static void PCF8575_set_input_mask(PCF8575_Parameter* par, uint16_t mask)
{
    par->input_mask = mask;
    PCF8575_writehbits(par, mask, HIGH);
}

static void PCF8575_writehbits(PCF8575_Parameter* par, uint16_t hbits, uint8_t state)
{
    if(state) par->state |=  hbits;
    else      par->state &= ~hbits;

    par->state |= par->input_mask; // Always preserve HIGH latch on input pins

    par->twi->start();
    par->twi->connect(par->pcf8575_id, TWI_WRITE);
    par->twi->master_write((uint8_t)(par->state & 0xFFU));
    par->twi->master_write((uint8_t)(par->state >> 8));
    par->twi->stop();
}

static uint16_t PCF8575_readhbits(PCF8575_Parameter* par, uint16_t hbits)
{
    U_word data;
    par->twi->start();
    par->twi->connect(par->pcf8575_id, TWI_READ);
    data.par.l = par->twi->master_read(TWI_ACK);
    data.par.h = par->twi->master_read(TWI_NACK);
    par->twi->stop();
    return (data.var & hbits);
}

/*** EOF ***/

