#ifndef __AVR_ATmega324A__
	#define __AVR_ATmega324A__
#endif

#define F_CPU 16000000UL

#include "atmega324a.h"

int main(void)
{
	uint8_t i = 0xFF;
	dev()->gpiob->ddr.var |= (1 << PB0);

	if (pgm_read_word(0x0000) == 0xFFFF) {
		for (i = 0; i < 6; i++)
		{
			dev()->gpiob->port.par.bit0 = 1;
			_delay_ms(50);
			dev()->gpiob->port.par.bit0 = 0;
			_delay_ms(50);
		}
	}else{
		for (i = 0; i < 6; i++)
		{
			dev()->gpiob->port.par.bit0 = 1;
			_delay_ms(500);
			dev()->gpiob->port.par.bit0 = 0;
			_delay_ms(500);
		}
	}  
	dev()->gpiob->ddr.var &= ~(1 << PB0);
	
	boot_rww_enable();
	
	asm("jmp 0");
}

// LINK: -Wl,--section-start=.text=0x7C00

