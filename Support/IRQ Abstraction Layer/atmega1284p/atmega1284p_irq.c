/******************************************************************************
	atmega1284p_irq.c
Author:   <sergio.salazar.santos@gmail.com>
License:  GNU General Public License
Hardware: ATmega1284P
*******************************************************************************/
#include "atmega1284p_irq.h"
#include <avr/interrupt.h>

/*-------------------------------------------------------------
    EXTERNAL INTERRUPTS
-------------------------------------------------------------*/

static irq_exti_t exti =
{
    .int0 = NULL,
    .int1 = NULL,
    .int2 = NULL
};

void __attribute__((weak)) int0_callback(void) {}
void __attribute__((weak)) int1_callback(void) {}
void __attribute__((weak)) int2_callback(void) {}

ISR(INT0_vect)
{
    if (irq()->exti->int0 != NULL)
        irq()->exti->int0();
    else
        int0_callback();
}

ISR(INT1_vect)
{
    if (irq()->exti->int1 != NULL)
        irq()->exti->int1();
    else
        int1_callback();
}

ISR(INT2_vect)
{
    if (irq()->exti->int2 != NULL)
        irq()->exti->int2();
    else
        int2_callback();
}

/*-------------------------------------------------------------
    PIN CHANGE INTERRUPTS
-------------------------------------------------------------*/

static irq_pcint_t pcint =
{
    .pcint0 = NULL,
    .pcint1 = NULL,
    .pcint2 = NULL,
    .pcint3 = NULL
};

void __attribute__((weak)) pcint0_callback(void) {}
void __attribute__((weak)) pcint1_callback(void) {}
void __attribute__((weak)) pcint2_callback(void) {}
void __attribute__((weak)) pcint3_callback(void) {}

ISR(PCINT0_vect)
{
    if (irq()->pcint->pcint0 != NULL)
        irq()->pcint->pcint0();
    else
        pcint0_callback();
}

ISR(PCINT1_vect)
{
    if (irq()->pcint->pcint1 != NULL)
        irq()->pcint->pcint1();
    else
        pcint1_callback();
}

ISR(PCINT2_vect)
{
    if (irq()->pcint->pcint2 != NULL)
        irq()->pcint->pcint2();
    else
        pcint2_callback();
}

ISR(PCINT3_vect)
{
    if (irq()->pcint->pcint3 != NULL)
        irq()->pcint->pcint3();
    else
        pcint3_callback();
}

/*-------------------------------------------------------------
    TIMERS
-------------------------------------------------------------*/

static irq_tim8_event_t  timer0 = {0};
static irq_tim16_event_t timer1 = {0};
static irq_tim8_event_t  timer2 = {0};
static irq_tim16_event_t timer3 = {0};

static irq_tim_t tim =
{
    .timer0 = &timer0,
    .timer1 = &timer1,
    .timer2 = &timer2,
    .timer3 = &timer3
};

/* TIMER0 */
void __attribute__((weak)) timer0_compa_callback(void) {}
void __attribute__((weak)) timer0_compb_callback(void) {}
void __attribute__((weak)) timer0_ovf_callback(void)   {}

ISR(TIMER0_COMPA_vect)
{
    if (irq()->timer->timer0->compa != NULL)
        irq()->timer->timer0->compa();
    else
        timer0_compa_callback();
}

ISR(TIMER0_COMPB_vect)
{
    if (irq()->timer->timer0->compb != NULL)
        irq()->timer->timer0->compb();
    else
        timer0_compb_callback();
}

ISR(TIMER0_OVF_vect)
{
    if (irq()->timer->timer0->ovf != NULL)
        irq()->timer->timer0->ovf();
    else
        timer0_ovf_callback();
}

/* TIMER1 */
void __attribute__((weak)) timer1_capt_callback(void)  {}
void __attribute__((weak)) timer1_compa_callback(void) {}
void __attribute__((weak)) timer1_compb_callback(void) {}
void __attribute__((weak)) timer1_ovf_callback(void)   {}

ISR(TIMER1_CAPT_vect)
{
    if (irq()->timer->timer1->capt != NULL)
        irq()->timer->timer1->capt();
    else
        timer1_capt_callback();
}

ISR(TIMER1_COMPA_vect)
{
    if (irq()->timer->timer1->compa != NULL)
        irq()->timer->timer1->compa();
    else
        timer1_compa_callback();
}

ISR(TIMER1_COMPB_vect)
{
    if (irq()->timer->timer1->compb != NULL)
        irq()->timer->timer1->compb();
    else
        timer1_compb_callback();
}

ISR(TIMER1_OVF_vect)
{
    if (irq()->timer->timer1->ovf != NULL)
        irq()->timer->timer1->ovf();
    else
        timer1_ovf_callback();
}

/* TIMER2 */
void __attribute__((weak)) timer2_compa_callback(void) {}
void __attribute__((weak)) timer2_compb_callback(void) {}
void __attribute__((weak)) timer2_ovf_callback(void)   {}

ISR(TIMER2_COMPA_vect)
{
    if (irq()->timer->timer2->compa != NULL)
        irq()->timer->timer2->compa();
    else
        timer2_compa_callback();
}

ISR(TIMER2_COMPB_vect)
{
    if (irq()->timer->timer2->compb != NULL)
        irq()->timer->timer2->compb();
    else
        timer2_compb_callback();
}

ISR(TIMER2_OVF_vect)
{
    if (irq()->timer->timer2->ovf != NULL)
        irq()->timer->timer2->ovf();
    else
        timer2_ovf_callback();
}

/* TIMER3 */
void __attribute__((weak)) timer3_capt_callback(void)  {}
void __attribute__((weak)) timer3_compa_callback(void) {}
void __attribute__((weak)) timer3_compb_callback(void) {}
void __attribute__((weak)) timer3_ovf_callback(void)   {}

ISR(TIMER3_CAPT_vect)
{
    if (irq()->timer->timer3->capt != NULL)
        irq()->timer->timer3->capt();
    else
        timer3_capt_callback();
}

ISR(TIMER3_COMPA_vect)
{
    if (irq()->timer->timer3->compa != NULL)
        irq()->timer->timer3->compa();
    else
        timer3_compa_callback();
}

ISR(TIMER3_COMPB_vect)
{
    if (irq()->timer->timer3->compb != NULL)
        irq()->timer->timer3->compb();
    else
        timer3_compb_callback();
}

ISR(TIMER3_OVF_vect)
{
    if (irq()->timer->timer3->ovf != NULL)
        irq()->timer->timer3->ovf();
    else
        timer3_ovf_callback();
}

/*-------------------------------------------------------------
    USART
-------------------------------------------------------------*/

static irq_usart_event_t usart0 = {0};
static irq_usart_event_t usart1 = {0};

static irq_uart_t uart =
{
    .usart0 = &usart0,
    .usart1 = &usart1
};

/* USART0 */
void __attribute__((weak)) usart0_rxc_callback(void)  {}
void __attribute__((weak)) usart0_udre_callback(void) {}
void __attribute__((weak)) usart0_txc_callback(void)  {}

ISR(USART0_RX_vect)
{
    if (irq()->uart->usart0->rxc != NULL)
        irq()->uart->usart0->rxc();
    else
        usart0_rxc_callback();
}

ISR(USART0_UDRE_vect)
{
    if (irq()->uart->usart0->udre != NULL)
        irq()->uart->usart0->udre();
    else
        usart0_udre_callback();
}

ISR(USART0_TX_vect)
{
    if (irq()->uart->usart0->txc != NULL)
        irq()->uart->usart0->txc();
    else
        usart0_txc_callback();
}

/* USART1 */
void __attribute__((weak)) usart1_rxc_callback(void)  {}
void __attribute__((weak)) usart1_udre_callback(void) {}
void __attribute__((weak)) usart1_txc_callback(void)  {}

ISR(USART1_RX_vect)
{
    if (irq()->uart->usart1->rxc != NULL)
        irq()->uart->usart1->rxc();
    else
        usart1_rxc_callback();
}

ISR(USART1_UDRE_vect)
{
    if (irq()->uart->usart1->udre != NULL)
        irq()->uart->usart1->udre();
    else
        usart1_udre_callback();
}

ISR(USART1_TX_vect)
{
    if (irq()->uart->usart1->txc != NULL)
        irq()->uart->usart1->txc();
    else
        usart1_txc_callback();
}

/*-------------------------------------------------------------
    SPI
-------------------------------------------------------------*/

static irq_spi_t spi =
{
    .stc = NULL
};

void __attribute__((weak)) spi_stc_callback(void) {}

ISR(SPI_STC_vect)
{
    if (irq()->spi->stc != NULL)
        irq()->spi->stc();
    else
        spi_stc_callback();
}

/*-------------------------------------------------------------
    TWI (I2C)
-------------------------------------------------------------*/

static irq_twi_t twi =
{
    .twi = NULL
};

void __attribute__((weak)) twi_callback(void) {}

ISR(TWI_vect)
{
    if (irq()->twi->twi != NULL)
        irq()->twi->twi();
    else
        twi_callback();
}

/*-------------------------------------------------------------
    ADC & ANALOG COMPARATOR
-------------------------------------------------------------*/

static irq_adc_t adc =
{
    .complete = NULL,
    .comp     = NULL
};

void __attribute__((weak)) adc_complete_callback(void) {}
void __attribute__((weak)) analog_comp_callback(void)  {}

ISR(ADC_vect)
{
    if (irq()->adc->complete != NULL)
        irq()->adc->complete();
    else
        adc_complete_callback();
}

ISR(ANALOG_COMP_vect)
{
    if (irq()->adc->comp != NULL)
        irq()->adc->comp();
    else
        analog_comp_callback();
}

/*-------------------------------------------------------------
    SYSTEM (EEPROM, SPM)
-------------------------------------------------------------*/

static irq_sys_t sys =
{
    .wdt       = NULL,
    .ee_ready  = NULL,
    .spm_ready = NULL
};

void __attribute__((weak)) wdt_callback(void)       {}
void __attribute__((weak)) ee_ready_callback(void)  {}
void __attribute__((weak)) spm_ready_callback(void) {}

ISR(WDT_vect)
{
    if (irq()->sys->wdt != NULL)
        irq()->sys->wdt();
    else
        wdt_callback();
}

ISR(EE_READY_vect)
{
    if (irq()->sys->ee_ready != NULL)
        irq()->sys->ee_ready();
    else
        ee_ready_callback();
}

ISR(SPM_READY_vect)
{
    if (irq()->sys->spm_ready != NULL)
        irq()->sys->spm_ready();
    else
        spm_ready_callback();
}

/*-------------------------------------------------------------
    ROOT
-------------------------------------------------------------*/

static IRQ_Handle irq_root =
{
    &exti,
    &pcint,
    &tim,
    &uart,
    &spi,
    &twi,
    &adc,
    &sys
};

IRQ_Handle *irq(void)
{
    return &irq_root;
}

/*** EOF ***/

