/********************************************************************
ATMEGA 324A IRQ
Author:   <sergio.salazar.santos@gmail.com>
License:  GNU General Public License
Hardware: Atmega 324A (Compatible with 164A/324A/644A/1284)
Date:     25122026 (updated)
********************************************************************/
#include "atmega324a_irq.h"

static irq_exti_t exti = {0};
static irq_pcint_t pcint = {0};
static irq_tim8_event_t timer0 = {0};
static irq_tim16_event_t timer1 = {0};
static irq_tim8_event_t timer2 = {0};
static irq_tim_t tim = { &timer0, &timer1, &timer2 };
static irq_usart_event_t usart0 = {0};
static irq_usart_event_t usart1 = {0};
static irq_spi_t spi = {0};
static irq_twi_t twi = {0};
static irq_adc_t adc = {0};
static irq_sys_t sys = {0};
static irq_uart_t uart = { &usart0, &usart1 };

static const IRQ_Handle irq_root = {
	&exti, &pcint, &tim, &uart, &spi, &twi, &adc, &sys
};

const IRQ_Handle *irq(void) { return &irq_root; }

/* External interrupts */
void __attribute__((weak)) int0_callback(void) {}
ISR(INT0_vect) { callback_t fn = irq_root.exti->int0; if (fn) fn(); else int0_callback(); }

void __attribute__((weak)) int1_callback(void) {}
ISR(INT1_vect) { callback_t fn = irq_root.exti->int1; if (fn) fn(); else int1_callback(); }

void __attribute__((weak)) int2_callback(void) {}
ISR(INT2_vect) { callback_t fn = irq_root.exti->int2; if (fn) fn(); else int2_callback(); }

/* Pin change interrupts */
void __attribute__((weak)) pcint0_callback(void) {}
ISR(PCINT0_vect) { callback_t fn = irq_root.pcint->pcint0; if (fn) fn(); else pcint0_callback(); }

void __attribute__((weak)) pcint1_callback(void) {}
ISR(PCINT1_vect) { callback_t fn = irq_root.pcint->pcint1; if (fn) fn(); else pcint1_callback(); }

void __attribute__((weak)) pcint2_callback(void) {}
ISR(PCINT2_vect) { callback_t fn = irq_root.pcint->pcint2; if (fn) fn(); else pcint2_callback(); }

void __attribute__((weak)) pcint3_callback(void) {}
ISR(PCINT3_vect) { callback_t fn = irq_root.pcint->pcint3; if (fn) fn(); else pcint3_callback(); }

/* Timer0 */
void __attribute__((weak)) timer0_compa_callback(void) {}
ISR(TIMER0_COMPA_vect) { callback_t fn = irq_root.timer->timer0->compa; if (fn) fn(); else timer0_compa_callback(); }

void __attribute__((weak)) timer0_compb_callback(void) {}
ISR(TIMER0_COMPB_vect) { callback_t fn = irq_root.timer->timer0->compb; if (fn) fn(); else timer0_compb_callback(); }

void __attribute__((weak)) timer0_ovf_callback(void) {}
ISR(TIMER0_OVF_vect) { callback_t fn = irq_root.timer->timer0->ovf; if (fn) fn(); else timer0_ovf_callback(); }

/* Timer1 */
void __attribute__((weak)) timer1_capt_callback(void) {}
ISR(TIMER1_CAPT_vect) { callback_t fn = irq_root.timer->timer1->capt; if (fn) fn(); else timer1_capt_callback(); }

void __attribute__((weak)) timer1_compa_callback(void) {}
ISR(TIMER1_COMPA_vect) { callback_t fn = irq_root.timer->timer1->compa; if (fn) fn(); else timer1_compa_callback(); }

void __attribute__((weak)) timer1_compb_callback(void) {}
ISR(TIMER1_COMPB_vect) { callback_t fn = irq_root.timer->timer1->compb; if (fn) fn(); else timer1_compb_callback(); }

void __attribute__((weak)) timer1_ovf_callback(void) {}
ISR(TIMER1_OVF_vect) { callback_t fn = irq_root.timer->timer1->ovf; if (fn) fn(); else timer1_ovf_callback(); }

/* Timer2 */
void __attribute__((weak)) timer2_compa_callback(void) {}
ISR(TIMER2_COMPA_vect) { callback_t fn = irq_root.timer->timer2->compa; if (fn) fn(); else timer2_compa_callback(); }

void __attribute__((weak)) timer2_compb_callback(void) {}
ISR(TIMER2_COMPB_vect) { callback_t fn = irq_root.timer->timer2->compb; if (fn) fn(); else timer2_compb_callback(); }

void __attribute__((weak)) timer2_ovf_callback(void) {}
ISR(TIMER2_OVF_vect) { callback_t fn = irq_root.timer->timer2->ovf; if (fn) fn(); else timer2_ovf_callback(); }

/* USART0 */
void __attribute__((weak)) usart0_rxc_callback(void) {}
ISR(USART0_RX_vect) { callback_t fn = irq_root.uart->usart0->rxc; if (fn) fn(); else usart0_rxc_callback(); }

void __attribute__((weak)) usart0_udre_callback(void) {}
ISR(USART0_UDRE_vect) { callback_t fn = irq_root.uart->usart0->udre; if (fn) fn(); else usart0_udre_callback(); }

void __attribute__((weak)) usart0_txc_callback(void) {}
ISR(USART0_TX_vect) { callback_t fn = irq_root.uart->usart0->txc; if (fn) fn(); else usart0_txc_callback(); }

/* USART1 */
void __attribute__((weak)) usart1_rxc_callback(void) {}
ISR(USART1_RX_vect) { callback_t fn = irq_root.uart->usart1->rxc; if (fn) fn(); else usart1_rxc_callback(); }

void __attribute__((weak)) usart1_udre_callback(void) {}
ISR(USART1_UDRE_vect) { callback_t fn = irq_root.uart->usart1->udre; if (fn) fn(); else usart1_udre_callback(); }

void __attribute__((weak)) usart1_txc_callback(void) {}
ISR(USART1_TX_vect) { callback_t fn = irq_root.uart->usart1->txc; if (fn) fn(); else usart1_txc_callback(); }

/* SPI, TWI, ADC, AC, System */
void __attribute__((weak)) spi_stc_callback(void) {}
ISR(SPI_STC_vect) { callback_t fn = irq_root.spi->stc; if (fn) fn(); else spi_stc_callback(); }

void __attribute__((weak)) twi_callback(void) {}
ISR(TWI_vect) { callback_t fn = irq_root.twi->twi; if (fn) fn(); else twi_callback(); }

void __attribute__((weak)) adc_complete_callback(void) {}
ISR(ADC_vect) { callback_t fn = irq_root.adc->complete; if (fn) fn(); else adc_complete_callback(); }

void __attribute__((weak)) analog_comp_callback(void) {}
ISR(ANALOG_COMP_vect) { callback_t fn = irq_root.adc->comp; if (fn) fn(); else analog_comp_callback(); }

void __attribute__((weak)) wdt_callback(void) {}
ISR(WDT_vect) { callback_t fn = irq_root.sys->wdt; if (fn) fn(); else wdt_callback(); }

void __attribute__((weak)) ee_ready_callback(void) {}
ISR(EE_READY_vect) { callback_t fn = irq_root.sys->ee_ready; if (fn) fn(); else ee_ready_callback(); }

void __attribute__((weak)) spm_ready_callback(void) {}
ISR(SPM_READY_vect) { callback_t fn = irq_root.sys->spm_ready; if (fn) fn(); else spm_ready_callback(); }

/*** EOF ***/

