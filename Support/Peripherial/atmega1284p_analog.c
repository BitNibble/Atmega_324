/*************************************************************************
ATMEGA 1284P ANALOG INPUT
Author:   <sergio.salazar.santos@gmail.com>
License:  GNU General Public License
Hardware: Atmega 1284P
Date:     12122026
*************************************************************************/
#include "atmega1284p_analog.h"

/*** Procedure & Function declaration ***/
void adc_enable(ANALOG_PARAMETER *par);
uint16_t ANALOG_read(uint8_t par_selection);
void default_ISR(void);

/*** Internal State ***/
static ANALOG_PARAMETER adc_default_par = {
	.VREFF = 1,
	.DIVISION_FACTOR = 128,
	.n_channel = 1,
	.channel = {0}
};
static ANALOG_CALLBACK adc_default_callback = {
	.isr = default_ISR
};
static const ANALOG_RUN adc_vtable = {
	.read = ANALOG_read
};
static ANALOG adc_setup = {
	.init = adc_enable,
	.callback = &adc_default_callback,
	.par = &adc_default_par,
	.run = &adc_vtable
};

static volatile uint16_t ADC_VALUE[MAX_CHANNEL] = {0};
static volatile uint8_t ADC_CHANNEL[MAX_CHANNEL] = {0};
static volatile uint8_t ADC_N_CHANNEL = 0;
static volatile uint8_t adc_selector = 0;
static volatile uint8_t adc_n_sample = 0;
static volatile uint16_t adc_sample = 0;

ANALOG* adc(void){ return &adc_setup; }

/*** Handler ***/
void adc_enable(ANALOG_PARAMETER *par)
{
	uint8_t i;
	uint8_t sreg_save = dev()->cpu->sreg.var;

	if(par && (par != &adc_default_par)){
		adc_default_par = *par;
	}
	par = &adc_default_par;

	dev()->cpu->sreg.var &= ~(1 << GLOBAL_INTERRUPT_ENABLE);

	if(!adc_default_callback.isr){
		adc_default_callback.isr = default_ISR;
	}

	ADC_N_CHANNEL = (par->n_channel > MAX_CHANNEL) ? MAX_CHANNEL : par->n_channel;
	adc_selector = 0;
	adc_n_sample = 0;
	adc_sample = 0;

	/******/
	dev()->adc->admux.var &= ~(3 << REFS0);
	switch(par->VREFF){
		case 0: // AREF, Internal Vref turned off
		break;
		case 1: // AVCC with external capacitor at AREF pin
		dev()->adc->admux.var |= (1 << REFS0);
		break;
		case 2: // Internal 1.1V Voltage Reference with external capacitor at AREF pin
		dev()->adc->admux.var |= (1 << REFS1);
		break;
		case 3: // Internal 2.56V Voltage Reference with external capacitor at AREF pin
		dev()->adc->admux.var |= (3 << REFS0);
		break;
		default:
		break;
	}

	dev()->adc->adcsra.var &= ~(7 << ADPS0);
	switch(par->DIVISION_FACTOR){
		case 2: // 1
		break;
		case 4: // 2
		dev()->adc->adcsra.var |= (1 << ADPS1);
		break;
		case 8: // 3
		dev()->adc->adcsra.var |= (3 << ADPS0);
		break;
		case 16: // 4
		dev()->adc->adcsra.var |= (1 << ADPS2);
		break;
		case 32: // 5
		dev()->adc->adcsra.var |= (5 << ADPS0);
		break;
		case 64: // 6
		dev()->adc->adcsra.var |= (3 << ADPS1);
		break;
		case 128: // 7
		dev()->adc->adcsra.var |= (7 << ADPS0);
		break;
		default:
		dev()->adc->adcsra.var |= (7 << ADPS0);
		break;
	}

	/******/
	dev()->adc->admux.var &= ~(1 << ADLAR);

	/******/
	for(i = 0; i < MAX_CHANNEL; i++){
		ADC_VALUE[i] = 0;
		ADC_CHANNEL[i] = (i < ADC_N_CHANNEL) ? (par->channel[i] & MUX_MASK) : 0;
	}

	dev()->adc->admux.var &= ~MUX_MASK;
	if(ADC_N_CHANNEL > 0){
		dev()->adc->admux.var |= ADC_CHANNEL[0];
	}

	/******/
	dev()->adc->adcsra.var &= ~(1 << ADATE);
	dev()->adc->adcsrb.var &= ~(7 << ADTS0);
	dev()->adc->adcsra.var |= ((1 << ADEN) | (1 << ADIE));

	if(ADC_N_CHANNEL > 0){
		dev()->adc->adcsra.var |= (1 << ADSC);
	}

	/******/
	dev()->cpu->sreg.var = sreg_save | (1 << GLOBAL_INTERRUPT_ENABLE);
}

/*** Procedure & Function definition ***/
uint16_t ANALOG_read(uint8_t par_selection)
{
	uint16_t val;
	uint8_t sreg_save;

	if(par_selection >= MAX_CHANNEL){
		return 0;
	}

	if(!(dev()->adc->adcsra.var & (1 << ADSC)) && (ADC_N_CHANNEL > 0)){
		dev()->adc->adcsra.var |= (1 << ADSC);
	}

	sreg_save = dev()->cpu->sreg.var;
	dev()->cpu->sreg.var &= ~(1 << GLOBAL_INTERRUPT_ENABLE);
	val = ADC_VALUE[par_selection];
	dev()->cpu->sreg.var = sreg_save;

	return val;
}

void default_ISR(void)
{
	uint16_t adc_tmp = ADC;

	if(ADC_N_CHANNEL == 0){
		return;
	}

	if(adc_n_sample < (1 << ADC_NUMBER_SAMPLE)){
		adc_n_sample++;
		adc_sample += adc_tmp;
		}else{
		ADC_VALUE[adc_selector] = adc_sample >> ADC_NUMBER_SAMPLE;
		adc_n_sample = 0;
		adc_sample = 0;

		if((adc_selector + 1) < ADC_N_CHANNEL){
			adc_selector++;
			}else{
			adc_selector = 0;
		}

		dev()->adc->admux.var &= ~MUX_MASK;
		dev()->adc->admux.var |= (ADC_CHANNEL[adc_selector] & MUX_MASK);
	}
}

ISR(ANALOG_INTERRUPT)
{
	if(adc_setup.callback->isr){
		adc_setup.callback->isr();
	}
}

/*** EOF ***/

