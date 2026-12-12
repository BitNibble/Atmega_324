/*************************************************************************
ATMEGA 1284P TIMER
Author:   <sergio.salazar.santos@gmail.com>
License:  GNU General Public License
Hardware: Atmega 1284P
Date:     12122026
*************************************************************************/
/*
** library
*/
#include "atmega1284p_timer.h"

/**** Procedure and Function declaration ****/
void tc0_enable(TIMER_PARAMETER *par);
void TIMER_COUNTER0_compoutmodeA(uint8_t par_compoutmode);
void TIMER_COUNTER0_compoutmodeB(uint8_t par_compoutmode);
void TIMER_COUNTER0_compareA(uint8_t par_compare);
void TIMER_COUNTER0_compareB(uint8_t par_compare);
void TIMER_COUNTER0_start(uint16_t par_prescaler);
void TIMER_COUNTER0_stop(void);
/******/
void tc1_enable(TIMER_PARAMETER *par);
void TIMER_COUNTER1_compoutmodeA(uint8_t par_compoutmode);
void TIMER_COUNTER1_compoutmodeB(uint8_t par_compoutmode);
void TIMER_COUNTER1_compareA(uint16_t par_compare);
void TIMER_COUNTER1_compareB(uint16_t par_compare);
void TIMER_COUNTER1_start(uint16_t par_prescaler);
void TIMER_COUNTER1_stop(void);
/******/
void tc2_enable(TIMER_PARAMETER *par);
void TIMER_COUNTER2_compoutmodeA(uint8_t par_compoutmode);
void TIMER_COUNTER2_compoutmodeB(uint8_t par_compoutmode);
void TIMER_COUNTER2_compareA(uint8_t par_compare);
void TIMER_COUNTER2_compareB(uint8_t par_compare);
void TIMER_COUNTER2_start(uint16_t par_prescaler);
void TIMER_COUNTER2_stop(void);
/******/
void tc3_enable(TIMER_PARAMETER *par);
void TIMER_COUNTER3_compoutmodeA(uint8_t par_compoutmode);
void TIMER_COUNTER3_compoutmodeB(uint8_t par_compoutmode);
void TIMER_COUNTER3_compareA(uint16_t par_compare);
void TIMER_COUNTER3_compareB(uint16_t par_compare);
void TIMER_COUNTER3_start(uint16_t par_prescaler);
void TIMER_COUNTER3_stop(void);

/*** Internal State TC0 ***/
static TIMER_PARAMETER tc0_default_par = { .wavegenmode = 0, .interrupt = 0 };
static TIMER_CALLBACK tc0_default_callback = { 0 };
static const TIMER8_RUN tc0_vtable = {
	.compoutmodeA = TIMER_COUNTER0_compoutmodeA,
	.compoutmodeB = TIMER_COUNTER0_compoutmodeB,
	.compareA = TIMER_COUNTER0_compareA,
	.compareB = TIMER_COUNTER0_compareB,
	.start = TIMER_COUNTER0_start,
	.stop = TIMER_COUNTER0_stop
};
static TIMER_COUNTER0 timer0_setup = {
	.init = tc0_enable,
	.callback = &tc0_default_callback,
	.par = &tc0_default_par,
	.run = &tc0_vtable
};
static uint8_t timer0_state;
TIMER_COUNTER0* tc0(void){ return &timer0_setup; }

/*** Internal State TC1 ***/
static TIMER_PARAMETER tc1_default_par = { .wavegenmode = 0, .interrupt = 0 };
static TIMER_CALLBACK tc1_default_callback = { 0 };
static const TIMER16_RUN tc1_vtable = {
	.compoutmodeA = TIMER_COUNTER1_compoutmodeA,
	.compoutmodeB = TIMER_COUNTER1_compoutmodeB,
	.compareA = TIMER_COUNTER1_compareA,
	.compareB = TIMER_COUNTER1_compareB,
	.start = TIMER_COUNTER1_start,
	.stop = TIMER_COUNTER1_stop
};
static TIMER_COUNTER1 timer1_setup = {
	.init = tc1_enable,
	.callback = &tc1_default_callback,
	.par = &tc1_default_par,
	.run = &tc1_vtable
};
static uint8_t timer1_state;
TIMER_COUNTER1* tc1(void){ return &timer1_setup; }

/*** Internal State TC2 ***/
static TIMER_PARAMETER tc2_default_par = { .wavegenmode = 0, .interrupt = 0 };
static TIMER_CALLBACK tc2_default_callback = { 0 };
static const TIMER8_RUN tc2_vtable = {
	.compoutmodeA = TIMER_COUNTER2_compoutmodeA,
	.compoutmodeB = TIMER_COUNTER2_compoutmodeB,
	.compareA = TIMER_COUNTER2_compareA,
	.compareB = TIMER_COUNTER2_compareB,
	.start = TIMER_COUNTER2_start,
	.stop = TIMER_COUNTER2_stop
};
static TIMER_COUNTER2 timer2_setup = {
	.init = tc2_enable,
	.callback = &tc2_default_callback,
	.par = &tc2_default_par,
	.run = &tc2_vtable
};
static uint8_t timer2_state;
TIMER_COUNTER2* tc2(void){ return &timer2_setup; }

/*** Internal State TC3 ***/
static TIMER_PARAMETER tc3_default_par = { .wavegenmode = 0, .interrupt = 0 };
static TIMER_CALLBACK tc3_default_callback = { 0 };
static const TIMER16_RUN tc3_vtable = {
	.compoutmodeA = TIMER_COUNTER3_compoutmodeA,
	.compoutmodeB = TIMER_COUNTER3_compoutmodeB,
	.compareA = TIMER_COUNTER3_compareA,
	.compareB = TIMER_COUNTER3_compareB,
	.start = TIMER_COUNTER3_start,
	.stop = TIMER_COUNTER3_stop
};
static TIMER_COUNTER3 timer3_setup = {
	.init = tc3_enable,
	.callback = &tc3_default_callback,
	.par = &tc3_default_par,
	.run = &tc3_vtable
};
static uint8_t timer3_state;
TIMER_COUNTER3* tc3(void){ return &timer3_setup; }

/**** Handler TC0 ****/
void tc0_enable(TIMER_PARAMETER *par)
{
	timer0_state = 0;
	if(!par){ par = &tc0_default_par; }

	dev()->tc0->ocr0a.var = 0xFF;
	dev()->tc0->ocr0b.var = 0xFF;
	dev()->tc0->tccr0a.var &= ~((1<<WGM00) | (1<<WGM01));
	dev()->tc0->tccr0b.var &= ~(1<<WGM02);
	switch(par->wavegenmode){
		case 1: // PWM, Phase Correct (TOP = 0xFF)
		dev()->tc0->tccr0a.var |= (1<<WGM00);
		break;
		case 2: // CTC (TOP = OCRA)
		dev()->tc0->tccr0a.var |= (1<<WGM01);
		break;
		case 3: // Fast PWM (TOP = 0xFF)
		dev()->tc0->tccr0a.var |= ((1<<WGM01) | (1<<WGM00));
		break;
		case 5: // PWM, Phase Correct (TOP = OCRA)
		dev()->tc0->tccr0b.var |= (1<<WGM02);
		dev()->tc0->tccr0a.var |= (1<<WGM00);
		break;
		case 7: // Fast PWM (TOP = OCRA)
		dev()->tc0->tccr0b.var |= (1<<WGM02);
		dev()->tc0->tccr0a.var |= ((1<<WGM01) | (1<<WGM00));
		break;
		default: // Normal (TOP = 0xFF)
		break;
	}
	dev()->tc0->timsk0.var &= ~((1<<OCIE0B) | (1<<OCIE0A) | (1<<TOIE0));
	switch(par->interrupt){
		case 1:
		dev()->tc0->timsk0.var |= (1<<TOIE0);
		dev()->cpu->sreg.par.i = 1;
		break;
		case 2:
		dev()->tc0->timsk0.var |= (1<<OCIE0A);
		dev()->cpu->sreg.par.i = 1;
		break;
		case 3:
		dev()->tc0->timsk0.var |= (1<<OCIE0B);
		dev()->cpu->sreg.par.i = 1;
		break;
		case 4:
		dev()->tc0->timsk0.var |= ((1<<OCIE0A) | (1<<OCIE0B));
		dev()->cpu->sreg.par.i = 1;
		break;
		case 5:
		dev()->tc0->timsk0.var |= ((1<<TOIE0) | (1<<OCIE0A) | (1<<OCIE0B));
		dev()->cpu->sreg.par.i = 1;
		break;
		case 6:
		dev()->tc0->timsk0.var |= ((1<<TOIE0) | (1<<OCIE0A));
		dev()->cpu->sreg.par.i = 1;
		break;
		case 7:
		dev()->tc0->timsk0.var |= ((1<<TOIE0) | (1<<OCIE0B));
		dev()->cpu->sreg.par.i = 1;
		break;
		default:
		break;
	}
}

void TIMER_COUNTER0_start(uint16_t par_prescaler)
{
	uint8_t timer0_prescaler;
	dev()->tc0->tccr0b.var &= ~((1<<CS02) | (1<<CS01) | (1<<CS00));
	if(timer0_state == 0){
		dev()->tc0->tcnt0.var = 0x00;
		switch(par_prescaler){
			case 0: // No clock source (Timer/Counter stopped).
			timer0_prescaler = 0x00;
			break;
			case 1: // clk T0S /1 (No prescaler)
			timer0_prescaler = (1<<CS00);
			break;
			case 8: // clk T0S /8 (From prescaler)
			timer0_prescaler = (1<<CS01);
			break;
			case 64: // clk T0S /64 (From prescaler)
			timer0_prescaler = ((1<<CS01) | (1<<CS00));
			break;
			case 256: // clk T0S /256 (From prescaler)
			timer0_prescaler = (1<<CS02);
			break;
			case 1024: // clk T0S /1024 (From prescaler)
			timer0_prescaler = ((1<<CS02) | (1<<CS00));
			break;
			case 6: // External clock source on T0 pin. Clock on falling edge.
			timer0_prescaler = ((1<<CS02) | (1<<CS01));
			break;
			case 7: // External clock source on T0 pin. Clock on rising edge.
			timer0_prescaler = ((1<<CS02) | (1<<CS01) | (1<<CS00));
			break;
			default: // clk T0S /1024 (From prescaler)
			timer0_prescaler = ((1<<CS02) | (1<<CS00));
			break;
		}
		dev()->tc0->tccr0b.var |= timer0_prescaler;
		timer0_state = 1;
	}
}

void TIMER_COUNTER0_compoutmodeA(uint8_t par_compoutmode)
{
	dev()->tc0->tccr0a.var &= ~((1<<COM0A1) | (1<<COM0A0));
	switch(par_compoutmode){
		case 1:
		dev()->gpiob->ddr.par.bit3 = 1;
		dev()->tc0->tccr0a.var |= (1<<COM0A0);
		break;
		case 2:
		dev()->gpiob->ddr.par.bit3 = 1;
		dev()->tc0->tccr0a.var |= (1<<COM0A1);
		break;
		case 3:
		dev()->gpiob->ddr.par.bit3 = 1;
		dev()->tc0->tccr0a.var |= ((1<<COM0A0) | (1<<COM0A1));
		break;
		default:
		break;
	}
}

void TIMER_COUNTER0_compoutmodeB(uint8_t par_compoutmode)
{
	dev()->tc0->tccr0a.var &= ~((1<<COM0B1) | (1<<COM0B0));
	switch(par_compoutmode){
		case 1:
		dev()->gpiob->ddr.par.bit4 = 1;
		dev()->tc0->tccr0a.var |= (1<<COM0B0);
		break;
		case 2:
		dev()->gpiob->ddr.par.bit4 = 1;
		dev()->tc0->tccr0a.var |= (1<<COM0B1);
		break;
		case 3:
		dev()->gpiob->ddr.par.bit4 = 1;
		dev()->tc0->tccr0a.var |= ((1<<COM0B0) | (1<<COM0B1));
		break;
		default:
		break;
	}
}

void TIMER_COUNTER0_compareA(uint8_t par_compare)
{
	dev()->tc0->ocr0a.var = par_compare;
}

void TIMER_COUNTER0_compareB(uint8_t par_compare)
{
	dev()->tc0->ocr0b.var = par_compare;
}

void TIMER_COUNTER0_stop(void)
{
	dev()->tc0->tccr0b.var &= ~((1<<CS02) | (1<<CS01) | (1<<CS00));
	timer0_state = 0;
}

/***** Handler TC1 *****/
void tc1_enable(TIMER_PARAMETER *par)
{
	timer1_state = 0;
	if(!par){ par = &tc1_default_par; }

	dev()->tc1->ocr1a.var = 0xFFFF;
	dev()->tc1->ocr1b.var = 0xFFFF;
	dev()->tc1->tccr1a.var &= ~((1<<WGM11) | (1<<WGM10));
	dev()->tc1->tccr1b.var &= ~((1<<WGM13) | (1<<WGM12));

	switch(par->wavegenmode){
		case 1: // PWM, Phase Correct, 8-bit (TOP = 0x00FF)
		dev()->tc1->tccr1a.var |= (1<<WGM10);
		break;
		case 2: // PWM, Phase Correct, 9-bit (TOP = 0x01FF)
		dev()->tc1->tccr1a.var |= (1<<WGM11);
		break;
		case 3: // PWM, Phase Correct, 10-bit (TOP = 0x03FF)
		dev()->tc1->tccr1a.var |= ((1<<WGM11) | (1<<WGM10));
		break;
		case 4: // CTC (TOP = OCR1A)
		dev()->tc1->tccr1b.var |= (1<<WGM12);
		break;
		case 5: // Fast PWM, 8-bit (TOP = 0x00FF)
		dev()->tc1->tccr1a.var |= (1<<WGM10);
		dev()->tc1->tccr1b.var |= (1<<WGM12);
		break;
		case 6: // Fast PWM, 9-bit (TOP = 0x01FF)
		dev()->tc1->tccr1a.var |= (1<<WGM11);
		dev()->tc1->tccr1b.var |= (1<<WGM12);
		break;
		case 7: // Fast PWM, 10-bit (TOP = 0x03FF)
		dev()->tc1->tccr1a.var |= ((1<<WGM11) | (1<<WGM10));
		dev()->tc1->tccr1b.var |= (1<<WGM12);
		break;
		case 8: // PWM, Phase and Frequency Correct (TOP = ICR1)
		dev()->tc1->tccr1b.var |= (1<<WGM13);
		break;
		case 9: // PWM, Phase and Frequency Correct (TOP = OCR1A)
		dev()->tc1->tccr1c.var &= ~((1<<FOC1A) | (1<<FOC1B));
		dev()->tc1->tccr1a.var |= (1<<WGM10);
		dev()->tc1->tccr1b.var |= (1<<WGM13);
		break;
		case 10: // PWM, Phase Correct (TOP = ICR1)
		dev()->tc1->tccr1a.var |= (1<<WGM11);
		dev()->tc1->tccr1b.var |= (1<<WGM13);
		break;
		case 11: // PWM, Phase Correct (TOP = OCR1A)
		dev()->tc1->tccr1c.var &= ~((1<<FOC1A) | (1<<FOC1B));
		dev()->tc1->tccr1a.var |= ((1<<WGM11) | (1<<WGM10));
		dev()->tc1->tccr1b.var |= (1<<WGM13);
		break;
		case 12: // CTC (TOP = ICR1)
		dev()->tc1->tccr1b.var |= ((1<<WGM13) | (1<<WGM12));
		break;
		case 14: // Fast PWM (TOP = ICR1)
		dev()->tc1->tccr1a.var |= (1<<WGM11);
		dev()->tc1->tccr1b.var |= ((1<<WGM13) | (1<<WGM12));
		break;
		case 15: // Fast PWM (TOP = OCR1A)
		dev()->tc1->tccr1c.var &= ~((1<<FOC1A) | (1<<FOC1B));
		dev()->tc1->tccr1a.var |= ((1<<WGM11) | (1<<WGM10));
		dev()->tc1->tccr1b.var |= ((1<<WGM13) | (1<<WGM12));
		break;
		default: // Normal (TOP = 0xFFFF)
		break;
	}
	dev()->tc1->timsk1.var &= ~((1<<ICIE1) | (1<<OCIE1A) | (1<<OCIE1B) | (1<<TOIE1));
	switch(par->interrupt){
		case 1:
		dev()->tc1->timsk1.var |= (1<<TOIE1);
		dev()->cpu->sreg.par.i = 1;
		break;
		case 2:
		dev()->tc1->timsk1.var |= (1<<OCIE1B);
		dev()->cpu->sreg.par.i = 1;
		break;
		case 3:
		dev()->tc1->timsk1.var |= (1<<OCIE1A);
		dev()->cpu->sreg.par.i = 1;
		break;
		case 4:
		dev()->tc1->timsk1.var |= (1<<ICIE1);
		dev()->cpu->sreg.par.i = 1;
		break;
		case 6:
		dev()->tc1->timsk1.var |= ((1<<OCIE1B) | (1<<TOIE1));
		dev()->cpu->sreg.par.i = 1;
		break;
		case 7:
		dev()->tc1->timsk1.var |= ((1<<OCIE1A) | (1<<TOIE1));
		dev()->cpu->sreg.par.i = 1;
		break;
		case 8:
		dev()->tc1->timsk1.var |= ((1<<OCIE1A) | (1<<OCIE1B));
		dev()->cpu->sreg.par.i = 1;
		break;
		case 9:
		dev()->tc1->timsk1.var |= ((1<<OCIE1A) | (1<<OCIE1B) | (1<<TOIE1));
		dev()->cpu->sreg.par.i = 1;
		break;
		default:
		break;
	}
}
void TIMER_COUNTER1_start(uint16_t par_prescaler)
{
	uint8_t timer1_prescaler;
	dev()->tc1->tccr1b.var &= ~((1<<CS12) | (1<<CS11) | (1<<CS10));
	if(timer1_state == 0){
		dev()->tc1->tcnt1.var = 0x0000;
		switch(par_prescaler){
			case 0: // No clock source (Timer/Counter stopped).
			timer1_prescaler = 0x00;
			break;
			case 1: // clkI/O/1 (No prescaling)
			timer1_prescaler = (1<<CS10);
			break;
			case 8: // clkI/O/8 (From prescaler)
			timer1_prescaler = (1<<CS11);
			break;
			case 64: // clkI/O/64 (From prescaler)
			timer1_prescaler = ((1<<CS11) | (1<<CS10));
			break;
			case 256: // clkI/O/256 (From prescaler)
			timer1_prescaler = (1<<CS12);
			break;
			case 1024: // clkI/O/1024 (From prescaler)
			timer1_prescaler = ((1<<CS12) | (1<<CS10));
			break;
			case 6: // External clock source on T1 pin. Clock on falling edge
			timer1_prescaler = ((1<<CS12) | (1<<CS11));
			break;
			case 7: // External clock source on T1 pin. Clock on rising edge
			timer1_prescaler = ((1<<CS12) | (1<<CS11) | (1<<CS10));
			break;
			default:
			timer1_prescaler = ((1<<CS12) | (1<<CS10));
			break;
		}
		dev()->tc1->tccr1b.var |= timer1_prescaler;
		timer1_state = 1;
	}
}
void TIMER_COUNTER1_compoutmodeA(uint8_t par_compoutmode)
{
	dev()->tc1->tccr1a.var &= ~((1<<COM1A1) | (1<<COM1A0));
	switch(par_compoutmode){
		case 1:
		dev()->gpiod->ddr.par.bit5 = 1;
		dev()->tc1->tccr1a.var |= (1<<COM1A0);
		break;
		case 2:
		dev()->gpiod->ddr.par.bit5 = 1;
		dev()->tc1->tccr1a.var |= (1<<COM1A1);
		break;
		case 3:
		dev()->gpiod->ddr.par.bit5 = 1;
		dev()->tc1->tccr1a.var |= ((1<<COM1A0) | (1<<COM1A1));
		break;
		default:
		break;
	}
}
void TIMER_COUNTER1_compoutmodeB(uint8_t par_compoutmode)
{
	dev()->tc1->tccr1a.var &= ~((1<<COM1B1) | (1<<COM1B0));
	switch(par_compoutmode){
		case 1:
		dev()->gpiod->ddr.par.bit4 = 1;
		dev()->tc1->tccr1a.var |= (1<<COM1B0);
		break;
		case 2:
		dev()->gpiod->ddr.par.bit4 = 1;
		dev()->tc1->tccr1a.var |= (1<<COM1B1);
		break;
		case 3:
		dev()->gpiod->ddr.par.bit4 = 1;
		dev()->tc1->tccr1a.var |= ((1<<COM1B0) | (1<<COM1B1));
		break;
		default:
		break;
	}
}
void TIMER_COUNTER1_compareA(uint16_t par_compare)
{
	dev()->tc1->ocr1a.var = par_compare;
}
void TIMER_COUNTER1_compareB(uint16_t par_compare)
{
	dev()->tc1->ocr1b.var = par_compare;
}
void TIMER_COUNTER1_stop(void)
{
	dev()->tc1->tccr1b.var &= ~((1<<CS12) | (1<<CS11) | (1<<CS10));
	timer1_state = 0;
}
/**** Handler TC2 *****/
void tc2_enable(TIMER_PARAMETER *par)
{
	timer2_state = 0;
	if(!par){ par = &tc2_default_par; }
	dev()->tc2->ocr2a.var = 0xFF;
	dev()->tc2->ocr2b.var = 0xFF;
	dev()->tc2->tccr2a.var &= ~((1<<WGM20) | (1<<WGM21));
	dev()->tc2->tccr2b.var &= ~(1<<WGM22);
	switch(par->wavegenmode){
		case 1: // PWM, Phase Correct (TOP = 0xFF)
		dev()->tc2->tccr2a.var |= (1<<WGM20);
		break;
		case 2: // CTC (TOP = OCRA)
		dev()->tc2->tccr2a.var |= (1<<WGM21);
		break;
		case 3: // Fast PWM (TOP = 0xFF)
		dev()->tc2->tccr2a.var |= ((1<<WGM20) | (1<<WGM21));
		break;
		case 5: // PWM, Phase Correct (TOP = OCRA)
		dev()->tc2->tccr2b.var &= ~((1<<FOC2A) | (1<<FOC2B));
		dev()->tc2->tccr2a.var |= (1<<WGM20);
		dev()->tc2->tccr2b.var |= (1<<WGM22);
		break;
		case 7: // Fast PWM (TOP = OCRA)
		dev()->tc2->tccr2b.var &= ~((1<<FOC2A) | (1<<FOC2B));
		dev()->tc2->tccr2a.var |= ((1<<WGM20) | (1<<WGM21));
		dev()->tc2->tccr2b.var |= (1<<WGM22);
		break;
		default: // Normal (TOP = 0xFF)
		break;
	}
	dev()->tc2->timsk2.var &= ~((1<<TOIE2) | (1<<OCIE2A) | (1<<OCIE2B));
	switch(par->interrupt){
		case 1:
		dev()->tc2->timsk2.var |= (1<<TOIE2);
		dev()->cpu->sreg.par.i = 1;
		break;
		case 2:
		dev()->tc2->timsk2.var |= (1<<OCIE2A);
		dev()->cpu->sreg.par.i = 1;
		break;
		case 3:
		dev()->tc2->timsk2.var |= (1<<OCIE2B);
		dev()->cpu->sreg.par.i = 1;
		break;
		case 4:
		dev()->tc2->timsk2.var |= ((1<<OCIE2A) | (1<<OCIE2B));
		dev()->cpu->sreg.par.i = 1;
		break;
		case 5:
		dev()->tc2->timsk2.var |= ((1<<OCIE2A) | (1<<OCIE2B) | (1<<TOIE2));
		dev()->cpu->sreg.par.i = 1;
		break;
		case 6:
		dev()->tc2->timsk2.var |= ((1<<TOIE2) | (1<<OCIE2A));
		dev()->cpu->sreg.par.i = 1;
		break;
		case 7:
		dev()->tc2->timsk2.var |= ((1<<TOIE2) | (1<<OCIE2B));
		dev()->cpu->sreg.par.i = 1;
		break;
		default:
		break;
	}
}
void TIMER_COUNTER2_start(uint16_t par_prescaler)
{
	uint8_t timer2_prescaler;
	dev()->tc2->tccr2b.var &= ~((1<<CS22) | (1<<CS21) | (1<<CS20));
	if(timer2_state == 0){
		dev()->tc2->tcnt2.var = 0x00;
		switch(par_prescaler){
			case 0: // No clock source (Timer/Counter stopped).
			timer2_prescaler = 0x00;
			break;
			case 1: // clkI/O/(No prescaler)
			timer2_prescaler = (1<<CS20);
			break;
			case 8: // clkI/O/8 (From prescaler)
			timer2_prescaler = (1<<CS21);
			break;
			case 32: // clkI/O/32 (From prescaler)
			timer2_prescaler = ((1<<CS21) | (1<<CS20));
			break;
			case 64: // clkI/O/64 (From prescaler)
			timer2_prescaler = (1<<CS22);
			break;
			case 128: // clkI/O/128 (From prescaler)
			timer2_prescaler = ((1<<CS22) | (1<<CS20));
			break;
			case 256: // clkI/O/256 (From prescaler)
			timer2_prescaler = ((1<<CS22) | (1<<CS21));
			break;
			case 1024: // clkI/O/1024 (From prescaler)
			timer2_prescaler = ((1<<CS22) | (1<<CS21) | (1<<CS20));
			break;
			default:
			timer2_prescaler = ((1<<CS22) | (1<<CS21) | (1<<CS20));
			break;
		}
		dev()->tc2->tccr2b.var |= timer2_prescaler;
		timer2_state = 1;
	}
}
void TIMER_COUNTER2_compoutmodeA(uint8_t par_compoutmode)
{
	dev()->tc2->tccr2a.var &= ~((1<<COM2A1) | (1<<COM2A0));
	switch(par_compoutmode){
		case 1:
		dev()->gpiod->ddr.par.bit7 = 1;
		dev()->tc2->tccr2a.var |= (1<<COM2A0);
		break;
		case 2:
		dev()->gpiod->ddr.par.bit7 = 1;
		dev()->tc2->tccr2a.var |= (1<<COM2A1);
		break;
		case 3:
		dev()->gpiod->ddr.par.bit7 = 1;
		dev()->tc2->tccr2a.var |= ((1<<COM2A0) | (1<<COM2A1));
		break;
		default:
		break;
	}
}
void TIMER_COUNTER2_compoutmodeB(uint8_t par_compoutmode)
{
	dev()->tc2->tccr2a.var &= ~((1<<COM2B1) | (1<<COM2B0));
	switch(par_compoutmode){
		case 1:
		dev()->gpiod->ddr.par.bit6 = 1;
		dev()->tc2->tccr2a.var |= (1<<COM2B0);
		break;
		case 2:
		dev()->gpiod->ddr.par.bit6 = 1;
		dev()->tc2->tccr2a.var |= (1<<COM2B1);
		break;
		case 3:
		dev()->gpiod->ddr.par.bit6 = 1;
		dev()->tc2->tccr2a.var |= ((1<<COM2B0) | (1<<COM2B1));
		break;
		default:
		break;
	}
}
void TIMER_COUNTER2_compareA(uint8_t par_compare)
{
	dev()->tc2->ocr2a.var = par_compare;
}
void TIMER_COUNTER2_compareB(uint8_t par_compare)
{
	dev()->tc2->ocr2b.var = par_compare;
}
void TIMER_COUNTER2_stop(void)
{
	dev()->tc2->tccr2b.var &= ~((1<<CS22) | (1<<CS21) | (1<<CS20));
	timer2_state = 0;
}
/***** Handler TC3 *****/
void tc3_enable(TIMER_PARAMETER *par)
{
	timer3_state = 0;
	if(!par){ par = &tc3_default_par; }
	dev()->tc3->ocr3a.var = 0xFFFF;
	dev()->tc3->ocr3b.var = 0xFFFF;
	dev()->tc3->tccr3a.var &= ~((1<<WGM31) | (1<<WGM30));
	dev()->tc3->tccr3b.var &= ~((1<<WGM33) | (1<<WGM32));
	switch(par->wavegenmode){
		case 1: // PWM, Phase Correct, 8-bit (TOP = 0x00FF)
		dev()->tc3->tccr3a.var |= (1<<WGM30);
		break;
		case 2: // PWM, Phase Correct, 9-bit (TOP = 0x01FF)
		dev()->tc3->tccr3a.var |= (1<<WGM31);
		break;
		case 3: // PWM, Phase Correct, 10-bit (TOP = 0x03FF)
		dev()->tc3->tccr3a.var |= ((1<<WGM31) | (1<<WGM30));
		break;
		case 4: // CTC (TOP = OCR3A)
		dev()->tc3->tccr3b.var |= (1<<WGM32);
		break;
		case 5: // Fast PWM, 8-bit (TOP = 0x00FF)
		dev()->tc3->tccr3a.var |= (1<<WGM30);
		dev()->tc3->tccr3b.var |= (1<<WGM32);
		break;
		case 6: // Fast PWM, 9-bit (TOP = 0x01FF)
		dev()->tc3->tccr3a.var |= (1<<WGM31);
		dev()->tc3->tccr3b.var |= (1<<WGM32);
		break;
		case 7: // Fast PWM, 10-bit (TOP = 0x03FF)
		dev()->tc3->tccr3a.var |= ((1<<WGM31) | (1<<WGM30));
		dev()->tc3->tccr3b.var |= (1<<WGM32);
		break;
		case 8: // PWM, Phase and Frequency Correct (TOP = ICR3)
		dev()->tc3->tccr3b.var |= (1<<WGM33);
		break;
		case 9: // PWM, Phase and Frequency Correct (TOP = OCR3A)
		dev()->tc3->tccr3c.var &= ~((1<<FOC3A) | (1<<FOC3B));
		dev()->tc3->tccr3a.var |= (1<<WGM30);
		dev()->tc3->tccr3b.var |= (1<<WGM33);
		break;
		case 10: // PWM, Phase Correct (TOP = ICR3)
		dev()->tc3->tccr3a.var |= (1<<WGM31);
		dev()->tc3->tccr3b.var |= (1<<WGM33);
		break;
		case 11: // PWM, Phase Correct (TOP = OCR3A)
		dev()->tc3->tccr3c.var &= ~((1<<FOC3A) | (1<<FOC3B));
		dev()->tc3->tccr3a.var |= ((1<<WGM31) | (1<<WGM30));
		dev()->tc3->tccr3b.var |= (1<<WGM33);
		break;
		case 12: // CTC (TOP = ICR3)
		dev()->tc3->tccr3b.var |= ((1<<WGM33) | (1<<WGM32));
		break;
		case 14: // Fast PWM (TOP = ICR3)
		dev()->tc3->tccr3a.var |= (1<<WGM31);
		dev()->tc3->tccr3b.var |= ((1<<WGM33) | (1<<WGM32));
		break;
		case 15: // Fast PWM (TOP = OCR3A)
		dev()->tc3->tccr3c.var &= ~((1<<FOC3A) | (1<<FOC3B));
		dev()->tc3->tccr3a.var |= ((1<<WGM31) | (1<<WGM30));
		dev()->tc3->tccr3b.var |= ((1<<WGM33) | (1<<WGM32));
		break;
		default: // Normal (TOP = 0xFFFF)
		break;
	}
	dev()->tc3->timsk3.var &= ~((1<<ICIE3) | (1<<OCIE3A) | (1<<OCIE3B) | (1<<TOIE3));
	switch(par->interrupt){
		case 1:
		dev()->tc3->timsk3.var |= (1<<TOIE3);
		dev()->cpu->sreg.par.i = 1;
		break;
		case 2:
		dev()->tc3->timsk3.var |= (1<<OCIE3B);
		dev()->cpu->sreg.par.i = 1;
		break;
		case 3:
		dev()->tc3->timsk3.var |= (1<<OCIE3A);
		dev()->cpu->sreg.par.i = 1;
		break;
		case 4:
		dev()->tc3->timsk3.var |= (1<<ICIE3);
		dev()->cpu->sreg.par.i = 1;
		break;
		case 6:
		dev()->tc3->timsk3.var |= ((1<<OCIE3B) | (1<<TOIE3));
		dev()->cpu->sreg.par.i = 1;
		break;
		case 7:
		dev()->tc3->timsk3.var |= ((1<<OCIE3A) | (1<<TOIE3));
		dev()->cpu->sreg.par.i = 1;
		break;
		case 8:
		dev()->tc3->timsk3.var |= ((1<<OCIE3A) | (1<<OCIE3B));
		dev()->cpu->sreg.par.i = 1;
		break;
		case 9:
		dev()->tc3->timsk3.var |= ((1<<OCIE3A) | (1<<OCIE3B) | (1<<TOIE3));
		dev()->cpu->sreg.par.i = 1;
		break;
		default:
		break;
	}
}
void TIMER_COUNTER3_start(uint16_t par_prescaler)
{
	uint8_t timer3_prescaler;
	dev()->tc3->tccr3b.var &= ~((1<<CS32) | (1<<CS31) | (1<<CS30));
	if(timer3_state == 0){
		dev()->tc3->tcnt3.var = 0x0000;
		switch(par_prescaler){
			case 0: // No clock source (Timer/Counter stopped).
			timer3_prescaler = 0x00;
			break;
			case 1: // clkI/O/1 (No prescaling)
			timer3_prescaler = (1<<CS30);
			break;
			case 8: // clkI/O/8 (From prescaler)
			timer3_prescaler = (1<<CS31);
			break;
			case 64: // clkI/O/64 (From prescaler)
			timer3_prescaler = ((1<<CS31) | (1<<CS30));
			break;
			case 256: // clkI/O/256 (From prescaler)
			timer3_prescaler = (1<<CS32);
			break;
			case 1024: // clkI/O/1024 (From prescaler)
			timer3_prescaler = ((1<<CS32) | (1<<CS30));
			break;
			case 6: // External clock source on T3 pin. Clock on falling edge
			timer3_prescaler = ((1<<CS32) | (1<<CS31));
			break;
			case 7: // External clock source on T3 pin. Clock on rising edge
			timer3_prescaler = ((1<<CS32) | (1<<CS31) | (1<<CS30));
			break;
			default:
			timer3_prescaler = ((1<<CS32) | (1<<CS30));
			break;
		}
		dev()->tc3->tccr3b.var |= timer3_prescaler;
		timer3_state = 1;
	}
}
void TIMER_COUNTER3_compoutmodeA(uint8_t par_compoutmode)
{
	dev()->tc3->tccr3a.var &= ~((1<<COM3A1) | (1<<COM3A0));
	switch(par_compoutmode){
		case 1:
		dev()->gpiob->ddr.par.bit6 = 1;
		dev()->tc3->tccr3a.var |= (1<<COM3A0);
		break;
		case 2:
		dev()->gpiob->ddr.par.bit6 = 1;
		dev()->tc3->tccr3a.var |= (1<<COM3A1);
		break;
		case 3:
		dev()->gpiob->ddr.par.bit6 = 1;
		dev()->tc3->tccr3a.var |= ((1<<COM3A0) | (1<<COM3A1));
		break;
		default:
		break;
	}
}
void TIMER_COUNTER3_compoutmodeB(uint8_t par_compoutmode)
{
	dev()->tc3->tccr3a.var &= ~((1<<COM3B1) | (1<<COM3B0));
	switch(par_compoutmode){
		case 1:
		dev()->gpiob->ddr.par.bit7 = 1;
		dev()->tc3->tccr3a.var |= (1<<COM3B0);
		break;
		case 2:
		dev()->gpiob->ddr.par.bit7 = 1;
		dev()->tc3->tccr3a.var |= (1<<COM3B1);
		break;
		case 3:
		dev()->gpiob->ddr.par.bit7 = 1;
		dev()->tc3->tccr3a.var |= ((1<<COM3B0) | (1<<COM3B1));
		break;
		default:
		break;
	}
}
void TIMER_COUNTER3_compareA(uint16_t par_compare)
{
	dev()->tc3->ocr3a.var = par_compare;
}
void TIMER_COUNTER3_compareB(uint16_t par_compare)
{
	dev()->tc3->ocr3b.var = par_compare;
}
void TIMER_COUNTER3_stop(void)
{
	dev()->tc3->tccr3b.var &= ~((1<<CS32) | (1<<CS31) | (1<<CS30));
	timer3_state = 0;
}
/*** EOF ***/

