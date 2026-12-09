/*************************************************************************
		DC Motor Control
Author:   <sergio.salazar.santos@gmail.com>
License:  GNU General Public License
Hardware: Atmega 324 at 8Mhz
Created: 30/12/2025
*************************************************************************/

#include "atmega324a.h"
#include "atmega324_timer.h"
#include "lcd0.h"
#include "l293d.h"
#include "explode.h"
#include "function.h"

#define INC_SPEED 50

TIMER_COUNTER0* tc0;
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

ISR(TIMER0_COMPA_vect) {
	if(ftdelayCycles(0, 5, NULL, NULL)){
		dev()->gpiob->port.par.bit0 ^= 1;
		ftdelayReset(0);
	}
}

int main(void)
{
	uint16_t inc = INC_SPEED;
	uint16_t inc_speed = INC_SPEED;
	uint16_t duty_cycle = 3000; // Inicial value
	lcd0_enable(&dev()->gpioc->ddr.var,&dev()->gpioc->pin.var,&dev()->gpioc->port.var);
	lcd0()->printf("DC Motor");
	l293d = l293d_enable(&dev()->gpiod->ddr.var,&dev()->gpiod->port.var,5,4,3);
	l293d.pwm_forward = pwm_forward;
	l293d.pwm_reverse = pwm_reverse;
	l293d.pwm_stop = pwm_stop;
	tc0 = tc0_enable(2,2); // mode
	tc0->start(1024); // pre-scaler
	tc1 = tc1_enable(15,0); // mode
	tc1->compareA(0x0FFF); // frequency
	tc1->compareB(duty_cycle); // duty cycle
	tc1->start(1); // pre-scaler
	dev()->gpiob->ddr.par.bit0 = 1;
	dev()->gpiob->port.par.bit0 = 1;
	dev()->gpioa->ddr.var = 0x00;
	dev()->gpioa->port.var = 0xF0;
	EXPLODE gpio = explode_enable();
	
	l293d.pwm_stop(&l293d.par);
	
    while (1) 
    {
		gpio.update(&gpio.par, dev()->gpioa->pin.var);
		
		if(gpio.par.LL & (1 << 6)){ 
			if( duty_cycle < 0x0FFF ){ 
				if(inc){
					inc--;
				}else{
					lcd0()->gotoxy(2,0); lcd0()->printf("UP  "); duty_cycle++; tc1->compareB(duty_cycle); 
					if(inc_speed) inc = inc_speed--;
				}
			}
		}
		if(gpio.par.LL & (1 << 7)){ 
			if( duty_cycle > 0x0000 ){ 
				if(inc){
					inc--;
				}else{
					lcd0()->gotoxy(2,0); lcd0()->printf("DOWN"); duty_cycle--; tc1->compareB(duty_cycle); 
					if(inc_speed) inc = inc_speed--;
				}
			}
		}
			
		if((gpio.par.LH & (1 << 6)) || (gpio.par.LH & (1 << 7))){ 
			lcd0()->gotoxy(2,0); lcd0()->printf("    "); 
			inc = INC_SPEED; inc_speed = INC_SPEED;
		}
		
		if(gpio.par.HL & (1 << 4)){
			lcd0()->gotoxy(1,0);
			lcd0()->printf("Forward");
			l293d.pwm_forward(&l293d.par);
		}
		
		if(gpio.par.LL & (1 << 5)){
			lcd0()->gotoxy(1,0);
			lcd0()->printf("Stop   ");
			l293d.pwm_stop(&l293d.par);
		}
		
		lcd0()->gotoxy(3,0);
		lcd0()->string("Duty Cycle: "); 
		lcd0()->string(func()->ftoa(duty_cycle/40.95, 1));
		lcd0()->string(" % "); 
    }
}

