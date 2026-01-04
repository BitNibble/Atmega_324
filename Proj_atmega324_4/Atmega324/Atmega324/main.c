/*************************************************************************
		DC Motor Control
Author:   <sergio.salazar.santos@gmail.com>
License:  GNU General Public License
Hardware: Atmega 324 at 8Mhz
Created: 30/12/2025
*************************************************************************/

#include "atmega324.h"
#include "atmega324_timer.h"
#include "lcd0.h"
#include "l293d.h"

TIMER_COUNTER1* tc1;
L293D_Handler l293d;

void pwm_forward(L293D_Parameter *par){
	*par->PORT |= (1 << par->pin1);
	tc1->compoutmodeB(3);
}

void pwm_reverse(L293D_Parameter *par){
	*par->PORT &= ~(1 << par->pin1);
	tc1->compoutmodeB(2);
}

void pwm_stop(L293D_Parameter *par){
	tc1->compoutmodeA(0);
	tc1->compoutmodeB(0);
	*par->PORT &= ~(1 << par->pin1);
	*par->PORT &= ~(1 << par->pin2);
}

int main(void)
{
	lcd0_enable(&dev()->gpioc->ddr.var,&dev()->gpioc->pin.var,&dev()->gpioc->port.var);
	lcd0()->printf("Hello, world!");
	l293d = l293d_enable(&dev()->gpiod->ddr.var,&dev()->gpiod->port.var,5,4,3);
	l293d.pwm_forward = pwm_forward;
	l293d.pwm_reverse = pwm_reverse;
	l293d.pwm_stop = pwm_stop;
	tc1 = tc1_enable(15,0); // mode
	tc1->compareA(0x0FFF); // frequency
	tc1->compareB(2400); // duty cycle
	tc1->start(1); // pre-scaler
	
	
    while (1) 
    {
		lcd0()->gotoxy(1,0);
		lcd0()->printf("Forward");
		l293d.pwm_forward(&l293d.par);
		_delay_ms(10000);
		lcd0()->gotoxy(1,0);
		lcd0()->printf("Reverse");
		l293d.pwm_reverse(&l293d.par);
		_delay_ms(10000);
		lcd0()->gotoxy(1,0);
		lcd0()->printf("Stop   ");
		l293d.pwm_stop(&l293d.par);
		_delay_ms(5000);
		
    }
}

