/********************************************************************
ATMEGA 324A IRQ
Author:   <sergio.salazar.santos@gmail.com>
License:  GNU General Public License
Hardware: Atmega 324A (Compatible with 164A/324A/644A/1284)
Date:     25122026 (updated)
********************************************************************/
#ifndef ATMEGA324A_IRQ_H
#define ATMEGA324A_IRQ_H

#include <stdint.h>
#include <stddef.h>
#include <avr/interrupt.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef void (*callback_t)(void);

typedef struct { callback_t int0, int1, int2; } irq_exti_t;
typedef struct { callback_t pcint0, pcint1, pcint2, pcint3; } irq_pcint_t;
typedef struct { callback_t compa, compb, ovf; } irq_tim8_event_t;
typedef struct { callback_t capt, compa, compb, ovf; } irq_tim16_event_t;
typedef struct { irq_tim8_event_t *timer0; irq_tim16_event_t *timer1; irq_tim8_event_t *timer2; } irq_tim_t;
typedef struct { callback_t rxc, udre, txc; } irq_usart_event_t;
typedef struct { irq_usart_event_t *usart0; irq_usart_event_t *usart1; } irq_uart_t;
typedef struct { callback_t stc; } irq_spi_t;
typedef struct { callback_t twi; } irq_twi_t;
typedef struct { callback_t complete, comp; } irq_adc_t;
typedef struct { callback_t wdt, ee_ready, spm_ready; } irq_sys_t;

typedef struct {
	irq_exti_t  *exti;
	irq_pcint_t *pcint;
	irq_tim_t   *timer;
	irq_uart_t  *uart;
	irq_spi_t   *spi;
	irq_twi_t   *twi;
	irq_adc_t   *adc;
	irq_sys_t   *sys;
} IRQ_Handle;

const IRQ_Handle *irq(void);

void int0_callback(void); void int1_callback(void); void int2_callback(void);
void pcint0_callback(void); void pcint1_callback(void); void pcint2_callback(void); void pcint3_callback(void);
void timer0_compa_callback(void); void timer0_compb_callback(void); void timer0_ovf_callback(void);
void timer1_capt_callback(void); void timer1_compa_callback(void); void timer1_compb_callback(void); void timer1_ovf_callback(void);
void timer2_compa_callback(void); void timer2_compb_callback(void); void timer2_ovf_callback(void);
void usart0_rxc_callback(void); void usart0_udre_callback(void); void usart0_txc_callback(void);
void usart1_rxc_callback(void); void usart1_udre_callback(void); void usart1_txc_callback(void);
void spi_stc_callback(void);
void twi_callback(void);
void adc_complete_callback(void); void analog_comp_callback(void);
void wdt_callback(void); void ee_ready_callback(void); void spm_ready_callback(void);

#ifdef __cplusplus
}
#endif

#endif
/*** EOF ***/

