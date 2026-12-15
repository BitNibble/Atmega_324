/*************************************************************************
Title:    Interrupt ANALOG INPUT
Author:   <sergio.salazar.santos@gmail.com>
License:  GNU General Public License
Date:     30062025
*************************************************************************/
#include <stdarg.h>
#include "atmega324_analog.h"

static ANALOG adc_setup;

static uint16_t ADC_VALUE[MAX_CHANNEL] = {0};
static uint8_t ADC_CHANNEL[MAX_CHANNEL] = {0};
uint8_t ADC_N_CHANNEL;
uint8_t adc_selector;
uint8_t adc_n_sample;
uint16_t adc_tmp;
uint16_t adc_sample;


/*** Procedure & Function declaration ***/
int ANALOG_read(int selection);
void ADC_ISR(void);

/*** Handler ***/
void adc_enable( uint8_t Vreff, uint8_t Divfactor, int n_channel, ... )
{
	va_list list;
	int i;
	
	dev()->cpu->sreg.var &= ~(1<<GLOBAL_INTERRUPT_ENABLE);
	
	ADC_N_CHANNEL = n_channel;
	adc_selector = 0;
	adc_n_sample = 0;
	// V-table
	adc_setup.read = ANALOG_read;
	/******/
	dev()->adc->admux.var &= ~(3<<REFS0);
	switch( Vreff ){
		case 0: //AREF, Internal Vref turned off
			break;
		case 1: //AVCC with external capacitor at AREF pin
			dev()->adc->admux.var |= (1<<REFS0);
			break;
		case 2: //Internal 1.1V Voltage Reference with external capacitor at AREF pin
			dev()->adc->admux.var |= (1<<REFS1);
			break;
		case 3: //Internal 2.56V Voltage Reference with external capacitor at AREF pin
			dev()->adc->admux.var |= (3<<REFS0);
			break;
		default:
			break;
	}
	
	dev()->adc->adcsra.var &= ~(7 << ADPS0);
	switch( Divfactor ) {
		case 2://1
			break;
		case 4://2
			dev()->adc->adcsra.var |= (1 << ADPS1);
			break;
		case 8://3
			dev()->adc->adcsra.var |= (3 << ADPS0);
			break;
		case 16://4
			dev()->adc->adcsra.var |= (1 << ADPS2);
			break;
		case 32://5
			dev()->adc->adcsra.var |= (5 << ADPS0);
			break;
		case 64://6
			dev()->adc->adcsra.var |= (3 << ADPS1);
			break;
		case 128://7
			dev()->adc->adcsra.var |= (7 << ADPS0);
			break;
		default:
			dev()->adc->adcsra.var |= (7 << ADPS0);
			break;
	}
	/******/
	dev()->adc->admux.var &= ~(1<<ADLAR);
	/******/
	va_start(list, n_channel);
	for( i=0; i < n_channel; i++ ) {
		ADC_CHANNEL[i] = va_arg(list, int);
	}
	va_end(list);
	dev()->adc->admux.var &= ~MUX_MASK;
	dev()->adc->admux.var |= (MUX_MASK & ADC_CHANNEL[adc_selector]);
	/******/
	dev()->adc->adcsra.var |= (1 << ADEN);
	dev()->adc->adcsra.var |= (1 << ADSC);
	dev()->adc->adcsra.var &= ~(1 << ADATE);
	dev()->adc->adcsrb.var &= ~(7 << ADTS0);
	dev()->adc->adcsra.var |= (1 << ADIE);
	/******/
	irq()->adc->complete = ADC_ISR;
	/******/
	dev()->cpu->sreg.var |= (1 << GLOBAL_INTERRUPT_ENABLE);
	/******/
}

ANALOG* adc(void){return &adc_setup;}

/*** Procedure & Function definition ***/
int ANALOG_read(int selection)
{
	uint8_t ADSC_FLAG;
	ADSC_FLAG = (1 << ADSC);
	if( !(dev()->adc->adcsra.var & ADSC_FLAG) ) {
		/***/
		dev()->adc->adcsra.var |= ADSC_FLAG;
	}
	return ADC_VALUE[selection];
}

void ADC_ISR(void)
{
	adc_tmp = ADCL;
	adc_tmp |= (ADCH << 8);
	if(adc_n_sample < (1 << ADC_NUMBER_SAMPLE)){
		adc_n_sample++;
		adc_sample += adc_tmp;
	}else{
		ADC_VALUE[adc_selector] = adc_sample >> ADC_NUMBER_SAMPLE;
		adc_n_sample = adc_sample = 0;
		
		if(adc_selector < ADC_N_CHANNEL)
			adc_selector++;
		else
			adc_selector = 0;
		dev()->adc->admux.var &= ~MUX_MASK;
		dev()->adc->admux.var |= (ADC_CHANNEL[adc_selector] & MUX_MASK);
	}
}

/*** EOF ***/

