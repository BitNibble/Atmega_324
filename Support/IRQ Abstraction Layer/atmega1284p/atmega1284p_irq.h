/******************************************************************************
	atmega1284p_irq.h
Author:   <sergio.salazar.santos@gmail.com>
License:  GNU General Public License
Hardware: ATmega1284P
*******************************************************************************/
#ifndef ATMEGA1284P_IRQ_H
	#define ATMEGA1284P_IRQ_H

#include <stdint.h>
#include <stddef.h>

#ifdef __cplusplus
extern "C"
{
#endif

/*-------------------------------------------------------------
    CALLBACK
-------------------------------------------------------------*/

typedef void (*callback_t)(void);

/*-------------------------------------------------------------
    EXTERNAL INTERRUPTS (INT0 - INT2)
-------------------------------------------------------------*/

typedef struct
{
    callback_t int0;
    callback_t int1;
    callback_t int2;

} irq_exti_t;

void int0_callback(void);
void int1_callback(void);
void int2_callback(void);

/*-------------------------------------------------------------
    PIN CHANGE INTERRUPTS (PCINT0 - PCINT3)
-------------------------------------------------------------*/

typedef struct
{
    callback_t pcint0;  // Port A (PCINT0..7)
    callback_t pcint1;  // Port B (PCINT8..15)
    callback_t pcint2;  // Port C (PCINT16..23)
    callback_t pcint3;  // Port D (PCINT24..31)

} irq_pcint_t;

void pcint0_callback(void);
void pcint1_callback(void);
void pcint2_callback(void);
void pcint3_callback(void);

/*-------------------------------------------------------------
    TIMERS (TIMER0, TIMER1, TIMER2, TIMER3)
-------------------------------------------------------------*/

typedef struct
{
    callback_t compa;   // Compare Match A
    callback_t compb;   // Compare Match B
    callback_t ovf;     // Overflow

} irq_tim8_event_t;

typedef struct
{
    callback_t capt;    // Input Capture
    callback_t compa;   // Compare Match A
    callback_t compb;   // Compare Match B
    callback_t ovf;     // Overflow

} irq_tim16_event_t;

typedef struct
{
    irq_tim8_event_t  *timer0;
    irq_tim16_event_t *timer1;
    irq_tim8_event_t  *timer2;
    irq_tim16_event_t *timer3;

} irq_tim_t;

/* TIMER0 (8-bit) */
void timer0_compa_callback(void);
void timer0_compb_callback(void);
void timer0_ovf_callback(void);

/* TIMER1 (16-bit) */
void timer1_capt_callback(void);
void timer1_compa_callback(void);
void timer1_compb_callback(void);
void timer1_ovf_callback(void);

/* TIMER2 (8-bit Async) */
void timer2_compa_callback(void);
void timer2_compb_callback(void);
void timer2_ovf_callback(void);

/* TIMER3 (16-bit) */
void timer3_capt_callback(void);
void timer3_compa_callback(void);
void timer3_compb_callback(void);
void timer3_ovf_callback(void);

/*-------------------------------------------------------------
    USART (USART0, USART1)
-------------------------------------------------------------*/

typedef struct
{
    callback_t rxc;     // RX Complete
    callback_t udre;    // Data Register Empty
    callback_t txc;     // TX Complete

} irq_usart_event_t;

typedef struct
{
    irq_usart_event_t *usart0;
    irq_usart_event_t *usart1;

} irq_uart_t;

/* USART0 */
void usart0_rxc_callback(void);
void usart0_udre_callback(void);
void usart0_txc_callback(void);

/* USART1 */
void usart1_rxc_callback(void);
void usart1_udre_callback(void);
void usart1_txc_callback(void);

/*-------------------------------------------------------------
    SPI
-------------------------------------------------------------*/

typedef struct
{
    callback_t stc;     // Serial Transfer Complete

} irq_spi_t;

void spi_stc_callback(void);

/*-------------------------------------------------------------
    TWI (I2C)
-------------------------------------------------------------*/

typedef struct
{
    callback_t twi;     // 2-wire Serial Interface

} irq_twi_t;

void twi_callback(void);

/*-------------------------------------------------------------
    ADC & ANALOG COMPARATOR
-------------------------------------------------------------*/

typedef struct
{
    callback_t complete; // ADC Conversion Complete
    callback_t comp;     // Analog Comparator

} irq_adc_t;

void adc_complete_callback(void);
void analog_comp_callback(void);

/*-------------------------------------------------------------
    SYSTEM (WDT, EEPROM, SPM)
-------------------------------------------------------------*/

typedef struct
{
    callback_t wdt;       // Watchdog Time-out
    callback_t ee_ready;  // EEPROM Ready
    callback_t spm_ready; // Store Program Memory Ready

} irq_sys_t;

void wdt_callback(void);
void ee_ready_callback(void);
void spm_ready_callback(void);

/*-------------------------------------------------------------
    ROOT
-------------------------------------------------------------*/

typedef struct
{
    irq_exti_t  *exti;
    irq_pcint_t *pcint;
    irq_tim_t   *timer;
    irq_uart_t  *uart;
    irq_spi_t   *spi;
    irq_twi_t   *twi;
    irq_adc_t   *adc;
    irq_sys_t   *sys;

} IRQ_Handle;

IRQ_Handle *irq(void);

#ifdef __cplusplus
}
#endif

#endif

/*** EOF ***/

