/*
 * Atmega324.c
 *
 * Created: 30/12/2025 13:09:33
 * Author : sergio.salazar.santos@gmail.com
 */ 

#include "atmega324.h"


int main(void)
{
    /* Replace with your application code */
    dev()->adc->didr0.par.adc0d = 1;
	dev()->tc1->ocr1a.var = 1000;
	
    while (1) 
    {
    }
}

