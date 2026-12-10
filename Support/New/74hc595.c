/*************************************************************************
    74HC595
Author:   <sergio.salazar.santos@gmail.com>
License:  GNU General Public License
Hardware: Atmega324A
Date:     10/12/2026
************************************************************************/
/*** Library ***/
#include "74hc595.h"

/*** Procedure and Function declaration ***/
static void HC595_shift_bit(hc595_parameter* par, uint8_t state);
static void HC595_shift_ibyte(hc595_parameter* par, uint8_t byte);
static void HC595_shift_byte(hc595_parameter* par, uint8_t byte);
static void HC595_ibyte(hc595_parameter* par, uint8_t byte);
static void HC595_byte(hc595_parameter* par, uint8_t byte);
static void HC595_shift_out(hc595_parameter* par);

/*** Shared V-Table ***/
static hc595_run run_setup = {
	.shift_bit   = HC595_shift_bit,
	.shift_ibyte = HC595_shift_ibyte,
	.shift_byte  = HC595_shift_byte,
	.ibyte       = HC595_ibyte,
	.byte        = HC595_byte,
	.out         = HC595_shift_out
};

/*** Handler ***/
HC595_Handle hc595_enable(Atmega324A_GpioRegister* gpio, uint8_t datapin, uint8_t clkpin, uint8_t outpin)
{
	uint8_t d_mask = (uint8_t)(1U << (datapin & 0x07));
	uint8_t c_mask = (uint8_t)(1U << (clkpin  & 0x07));
	uint8_t o_mask = (uint8_t)(1U << (outpin  & 0x07));

	gpio->ddr.var  |=  (d_mask | c_mask | o_mask);
	gpio->port.var &= ~(d_mask | c_mask | o_mask);

	HC595_Handle setup_hc595 = {
		.par = {
			.gpio      = gpio,
			.data_mask = d_mask,
			.clk_mask  = c_mask,
			.out_mask  = o_mask
		},
		.run = &run_setup
	};

	return setup_hc595;
}

/*** Procedure and Function definition ***/
static void HC595_shift_bit(hc595_parameter* par, uint8_t state)
{
	if(state)
		par->gpio->port.var |= par->data_mask;
	else
		par->gpio->port.var &= ~par->data_mask;

	par->gpio->port.var |= par->clk_mask;
	par->gpio->port.var &= ~par->clk_mask;
}

static void HC595_shift_ibyte(hc595_parameter* par, uint8_t byte)
{
	for(uint8_t i = 0; i < 8U; i++)
		HC595_shift_bit(par, byte & (uint8_t)(1U << i));
}

static void HC595_ibyte(hc595_parameter* par, uint8_t byte)
{
	HC595_shift_ibyte(par, byte);
	HC595_shift_out(par);
}

static void HC595_shift_byte(hc595_parameter* par, uint8_t byte)
{
	for(uint8_t i = 0; i < 8U; i++)
		HC595_shift_bit(par, byte & (uint8_t)(0x80U >> i));
}

static void HC595_byte(hc595_parameter* par, uint8_t byte)
{
	HC595_shift_byte(par, byte);
	HC595_shift_out(par);
}

static void HC595_shift_out(hc595_parameter* par)
{
	par->gpio->port.var |= par->out_mask;
	par->gpio->port.var &= ~par->out_mask;
}

/*** EOF ***/

