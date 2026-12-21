/*************************************************************************
    ATMEGA324_ANALOG (Interrupt-Driven Multi-Channel Oversampled ADC)
Author:   <sergio.salazar.santos@gmail.com>
License:  GNU General Public License
Hardware: ATmega324A / ATmega324P / ATmega324PA
Date:     21/12/2026
*************************************************************************/
#include <stdarg.h>
#include "atmega324_analog.h"

static ANALOG adc_setup;

static volatile uint16_t ADC_VALUE[MAX_CHANNEL] = {0};
static volatile uint8_t ADC_CHANNEL[MAX_CHANNEL] = {0};
static volatile uint8_t ADC_N_CHANNEL;
static volatile uint8_t adc_selector;
static volatile uint8_t adc_n_sample;
static volatile uint16_t adc_sample;

/*** Procedure & Function declaration ***/
int ANALOG_read(int selection);
void ANALOG_disable(void);
static void ADC_ISR(void);

/*** Handler ***/
void adc_enable(uint8_t Vreff, uint8_t Divfactor, int n_channel, ...)
{
	va_list list;

	if(n_channel <= 0){
		ADC_N_CHANNEL = 1;
	} else if(n_channel > MAX_CHANNEL){
		ADC_N_CHANNEL = MAX_CHANNEL;
	} else {
		ADC_N_CHANNEL = (uint8_t)n_channel;
	}

	ATOMIC_BLOCK(ATOMIC_RESTORESTATE)
	{
		// Power up ADC (PRADC = bit 0 of PRR0) & release ACME comparator override
		dev()->cpu->prr0.var &= ~(1 << PRADC);
		dev()->adc->adcsrb.par.acme = 0;

		adc_selector = 0;
		adc_n_sample = 0;
		adc_sample   = 0;

		// V-table
		adc_setup.read    = ANALOG_read;
		adc_setup.disable = ANALOG_disable;

		// Voltage Reference (0 = AREF, 1 = AVcc, 2 = Internal 1.1V, 3 = Internal 2.56V)
		dev()->adc->admux.var &= ~(3 << REFS0);
		switch(Vreff){
			case 0: // AREF, Internal Vref turned off
				adc_setup.par.VREFF = 0;
				break;
			case 1: // AVCC with external capacitor at AREF pin
				dev()->adc->admux.var |= (1 << REFS0);
				adc_setup.par.VREFF = 1;
				break;
			case 2: // Internal 1.1V Voltage Reference
				dev()->adc->admux.var |= (1 << REFS1);
				adc_setup.par.VREFF = 2;
				break;
			case 3: // Internal 2.56V Voltage Reference
				dev()->adc->admux.var |= (3 << REFS0);
				adc_setup.par.VREFF = 3;
				break;
			default:
				dev()->adc->admux.var |= (1 << REFS0);
				adc_setup.par.VREFF = 1;
				break;
		}

		// Prescaler
		dev()->adc->adcsra.var &= ~(7 << ADPS0);
		switch(Divfactor){
			case 2:
				dev()->adc->adcsra.var |= (1 << ADPS0);
				adc_setup.par.DIVISION_FACTOR = 2;
				break;
			case 4:
				dev()->adc->adcsra.var |= (2 << ADPS0);
				adc_setup.par.DIVISION_FACTOR = 4;
				break;
			case 8:
				dev()->adc->adcsra.var |= (3 << ADPS0);
				adc_setup.par.DIVISION_FACTOR = 8;
				break;
			case 16:
				dev()->adc->adcsra.var |= (4 << ADPS0);
				adc_setup.par.DIVISION_FACTOR = 16;
				break;
			case 32:
				dev()->adc->adcsra.var |= (5 << ADPS0);
				adc_setup.par.DIVISION_FACTOR = 32;
				break;
			case 64:
				dev()->adc->adcsra.var |= (6 << ADPS0);
				adc_setup.par.DIVISION_FACTOR = 64;
				break;
			case 128:
			default:
				dev()->adc->adcsra.var |= (7 << ADPS0);
				adc_setup.par.DIVISION_FACTOR = 128;
				break;
		}

		// Right-adjust 10-bit result
		dev()->adc->admux.var &= ~(1 << ADLAR);

		// Parse channel/gain list & set single-ended PA0..PA7 pins as high-Z analog inputs
		va_start(list, n_channel);
		for(uint8_t i = 0; i < ADC_N_CHANNEL; i++){
			uint8_t ch = (uint8_t)va_arg(list, int);
			ADC_CHANNEL[i] = ch;
			ADC_VALUE[i]   = 0;

			if(ch <= 7){
				dev()->gpioa->ddr.var  &= ~(1 << ch);
				dev()->gpioa->port.var &= ~(1 << ch);
				dev()->adc->didr0.var  |= (1 << ch);
			}
		}
		va_end(list);

		// Select initial MUX channel
		dev()->adc->admux.var = (dev()->adc->admux.var & ~MUX_MASK) | (MUX_MASK & ADC_CHANNEL[0]);

		// Register callback before enabling interrupts
		irq()->adc->complete = ADC_ISR;

		// Disable auto-trigger, enable ADC, clear stale ADIF, enable IRQ, and start conversion
		dev()->adc->adcsra.var &= ~(1 << ADATE);
		dev()->adc->adcsrb.var &= ~(7 << ADTS0);
		dev()->adc->adcsra.var |= (1 << ADEN) | (1 << ADIF) | (1 << ADIE) | (1 << ADSC);
	}

	dev()->cpu->sreg.var |= (1 << GLOBAL_INTERRUPT_ENABLE);
}

ANALOG* adc(void){ return &adc_setup; }

/*** Procedure & Function definition ***/
int ANALOG_read(int selection)
{
	uint16_t val;

	if(selection < 0 || selection >= ADC_N_CHANNEL){
		return 0;
	}

	ATOMIC_BLOCK(ATOMIC_RESTORESTATE)
	{
		val = ADC_VALUE[selection];
	}
	return (int)val;
}

void ANALOG_disable(void)
{
	ATOMIC_BLOCK(ATOMIC_RESTORESTATE)
	{
		dev()->adc->adcsra.var &= ~((1 << ADEN) | (1 << ADIE) | (1 << ADIF));
		irq()->adc->complete = NULL;
		dev()->cpu->prr0.var |= (1 << PRADC);
	}
}

static void ADC_ISR(void)
{
	uint16_t adc_tmp = dev()->adc->adc.var;

	adc_sample += adc_tmp;
	adc_n_sample++;

	if(adc_n_sample >= (1 << ADC_NUMBER_SAMPLE)){
		ADC_VALUE[adc_selector] = adc_sample >> ADC_NUMBER_SAMPLE;
		adc_n_sample = 0;
		adc_sample   = 0;

		if((adc_selector + 1) < ADC_N_CHANNEL){
			adc_selector++;
		} else {
			adc_selector = 0;
		}
		dev()->adc->admux.var = (dev()->adc->admux.var & ~MUX_MASK) | (ADC_CHANNEL[adc_selector] & MUX_MASK);
	}

	// Automatically trigger next conversion in background
	dev()->adc->adcsra.var |= (1 << ADSC);
}

/*** EOF ***/

