/**********************************************************************
    74HC595 (Cascaded 8-Bit Serial-In / Parallel-Out Shift Register)
Author:   <sergio.salazar.santos@gmail.com>
License:  GNU General Public License
Hardware: Atmega324A
Date:     10/12/2026
**********************************************************************/
/*** Library ***/
#include "hc74595.h"

/*** Procedure & Function Declaration ***/
static void HC595_latch(hc74595_par* par);
static void HC595_flush(hc74595_par* par);
static void HC595_write_byte(hc74595_par* par, uint8_t data);
static void HC595_write_word(hc74595_par* par, uint16_t data);
static void HC595_write_chain(hc74595_par* par, const uint8_t* data, uint8_t len);
static void HC595_set_bit(hc74595_par* par, uint8_t pin_index);
static void HC595_clear_bit(hc74595_par* par, uint8_t pin_index);
static void HC595_toggle_bit(hc74595_par* par, uint8_t pin_index);
static void HC595_write_bit(hc74595_par* par, uint8_t pin_index, uint8_t val);
static uint8_t HC595_get_bit(hc74595_par* par, uint8_t pin_index);
static void HC595_clear_all(hc74595_par* par);
static void HC595_set_all(hc74595_par* par);
static void HC595_output_enable(hc74595_par* par, uint8_t enable);
static void HC595_bit_order(hc74595_par* par, uint8_t order);
static void HC595_auto_latch(hc74595_par* par, uint8_t enable);

/*** Shared V-Table ***/
static hc74595_run run_setup = {
    .latch         = HC595_latch,
    .flush         = HC595_flush,
    .write_byte    = HC595_write_byte,
    .write_word    = HC595_write_word,
    .write_chain   = HC595_write_chain,
    .set_bit       = HC595_set_bit,
    .clear_bit     = HC595_clear_bit,
    .toggle_bit    = HC595_toggle_bit,
    .write_bit     = HC595_write_bit,
    .get_bit       = HC595_get_bit,
    .clear_all     = HC595_clear_all,
    .set_all       = HC595_set_all,
    .output_enable = HC595_output_enable,
    .bit_order     = HC595_bit_order,
    .auto_latch    = HC595_auto_latch
};

/*** Constructor ***/
HC74595_Handle hc74595_enable(
    Atmega324A_GpioRegister* gpio,
    uint8_t ds_bit,
    uint8_t shcp_bit,
    uint8_t stcp_bit,
    uint8_t oe_bit,
    uint8_t mr_bit,
    uint8_t num_chips
)
{
    uint8_t ds_m   = (uint8_t)(1U << (ds_bit   & 0x07));
    uint8_t shcp_m = (uint8_t)(1U << (shcp_bit & 0x07));
    uint8_t stcp_m = (uint8_t)(1U << (stcp_bit & 0x07));
    uint8_t oe_m   = (oe_bit < 8U) ? (uint8_t)(1U << oe_bit) : 0U;
    uint8_t mr_m   = (mr_bit < 8U) ? (uint8_t)(1U << mr_bit) : 0U;

    uint8_t chips = (num_chips >= 1U && num_chips <= HC595_MAX_CHIPS) ? num_chips : 1U;

    // Configure control pins as outputs
    gpio->ddr.var  |= (ds_m | shcp_m | stcp_m | oe_m | mr_m);
    gpio->port.var &= ~(ds_m | shcp_m | stcp_m | oe_m); // OE LOW (outputs enabled), clocks LOW

    if(mr_m){
        // Pulse MR (active-low) to reset shift register hardware on startup, then keep HIGH
        gpio->port.var &= ~mr_m;
        asm volatile("nop\n\t nop\n\t");
        gpio->port.var |= mr_m;
    }

    HC74595_Handle setup = {
        .par = {
            .gpio       = gpio,
            .ds_mask    = ds_m,
            .shcp_mask  = shcp_m,
            .stcp_mask  = stcp_m,
            .oe_mask    = oe_m,
            .mr_mask    = mr_m,
            .num_chips  = chips,
            .bit_order  = HC595_MSB_FIRST,
            .auto_latch = 1U,
            .state      = {0}
        },
        .run = &run_setup
    };

    HC595_flush(&setup.par);
    return setup;
}

/*** Internal Byte Shifter ***/
static void HC595_shift_byte(hc74595_par* par, uint8_t data)
{
    for(uint8_t i = 0; i < 8U; i++){
        uint8_t bit_val;
        if(par->bit_order == HC595_MSB_FIRST){
            bit_val = (data & (uint8_t)(0x80U >> i));
        } else {
            bit_val = (data & (uint8_t)(0x01U << i));
        }

        if(bit_val){
            par->gpio->port.var |= par->ds_mask;
        } else {
            par->gpio->port.var &= ~par->ds_mask;
        }

        // Rising edge on SHCP shifts bit into register
        par->gpio->port.var |= par->shcp_mask;
        asm volatile("nop\n\t");
        par->gpio->port.var &= ~par->shcp_mask;
    }
}

/*** Procedure & Function Definition ***/
static void HC595_latch(hc74595_par* par)
{
    par->gpio->port.var |= par->stcp_mask;
    asm volatile("nop\n\t");
    par->gpio->port.var &= ~par->stcp_mask;
}

static void HC595_flush(hc74595_par* par)
{
    // Shift furthest chip first (num_chips - 1 down to 0) so state[0] ends up in chip 0
    for(int8_t c = (int8_t)(par->num_chips - 1U); c >= 0; c--){
        HC595_shift_byte(par, par->state[c]);
    }
    if(par->auto_latch){
        HC595_latch(par);
    }
}

static void HC595_write_byte(hc74595_par* par, uint8_t data)
{
    par->state[0] = data;
    HC595_flush(par);
}

static void HC595_write_word(hc74595_par* par, uint16_t data)
{
    par->state[0] = (uint8_t)(data & 0xFFU);
    if(par->num_chips >= 2U){
        par->state[1] = (uint8_t)(data >> 8);
    }
    HC595_flush(par);
}

static void HC595_write_chain(hc74595_par* par, const uint8_t* data, uint8_t len)
{
    if(!data) return;
    uint8_t count = (len < par->num_chips) ? len : par->num_chips;
    for(uint8_t i = 0; i < count; i++){
        par->state[i] = data[i];
    }
    HC595_flush(par);
}

static void HC595_set_bit(hc74595_par* par, uint8_t pin_index)
{
    uint8_t chip = pin_index >> 3;
    uint8_t bit  = pin_index & 0x07U;
    if(chip < par->num_chips){
        par->state[chip] |= (uint8_t)(1U << bit);
        HC595_flush(par);
    }
}

static void HC595_clear_bit(hc74595_par* par, uint8_t pin_index)
{
    uint8_t chip = pin_index >> 3;
    uint8_t bit  = pin_index & 0x07U;
    if(chip < par->num_chips){
        par->state[chip] &= (uint8_t)~(1U << bit);
        HC595_flush(par);
    }
}

static void HC595_toggle_bit(hc74595_par* par, uint8_t pin_index)
{
    uint8_t chip = pin_index >> 3;
    uint8_t bit  = pin_index & 0x07U;
    if(chip < par->num_chips){
        par->state[chip] ^= (uint8_t)(1U << bit);
        HC595_flush(par);
    }
}

static void HC595_write_bit(hc74595_par* par, uint8_t pin_index, uint8_t val)
{
    if(val){
        HC595_set_bit(par, pin_index);
    } else {
        HC595_clear_bit(par, pin_index);
    }
}

static uint8_t HC595_get_bit(hc74595_par* par, uint8_t pin_index)
{
    uint8_t chip = pin_index >> 3;
    uint8_t bit  = pin_index & 0x07U;
    if(chip < par->num_chips){
        return (par->state[chip] & (uint8_t)(1U << bit)) ? 1U : 0U;
    }
    return 0U;
}

static void HC595_clear_all(hc74595_par* par)
{
    for(uint8_t i = 0; i < par->num_chips; i++){
        par->state[i] = 0x00U;
    }
    HC595_flush(par);
}

static void HC595_set_all(hc74595_par* par)
{
    for(uint8_t i = 0; i < par->num_chips; i++){
        par->state[i] = 0xFFU;
    }
    HC595_flush(par);
}

static void HC595_output_enable(hc74595_par* par, uint8_t enable)
{
    if(!par->oe_mask) return;
    if(enable){
        par->gpio->port.var &= ~par->oe_mask; // OE is active-low
    } else {
        par->gpio->port.var |= par->oe_mask;
    }
}

static void HC595_bit_order(hc74595_par* par, uint8_t order)
{
    par->bit_order = (order == HC595_LSB_FIRST) ? HC595_LSB_FIRST : HC595_MSB_FIRST;
}

static void HC595_auto_latch(hc74595_par* par, uint8_t enable)
{
    par->auto_latch = enable ? 1U : 0U;
}

/*** EOF ***/

