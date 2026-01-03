/*
 * Atmega324.c
 *
 * Created: 30/12/2025
 * Author : sergio.salazar.santos@gmail.com
 */ 

#include "atmega324.h"
#include "lcd0.h"
#include "l293d.h"

L293D_Handler l293d;

int main(void)
{
	lcd0_enable(&dev()->gpioc->ddr.var,&dev()->gpioc->pin.var,&dev()->gpioc->port.var);
	lcd0()->printf("Hello, world!");
	//l293d = l293d_enable();
    /* Replace with your application code */
    dev()->adc->didr0.par.adc0d = 1;
	dev()->tc1->ocr1a.var = 1000;
	
    while (1) 
    {
    }
}

