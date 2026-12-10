/**********************************************************************
    PCF8575 (16-Bit Quasi-Bidirectional I2C GPIO Expander)
Author:   <sergio.salazar.santos@gmail.com>
License:  GNU General Public License
Hardware: Atmega324A (TWI / I2C)
Date:     10/12/2026
**********************************************************************/
#ifndef _PCF8575_H_
	#define _PCF8575_H_

/*** Library ***/
#include "atmega324a.h"
#include "atmega324a_twi.h"

/*** Constant & Macro ***/
#ifndef HIGH
	#define HIGH 0xFF
#endif
#ifndef LOW
	#define LOW 0x00
#endif

#define PCF8575_BASE_ADDRESS 0x20

/*** Parameter ***/
typedef struct {
    TWI_Handler* twi;
    uint8_t pcf8575_id;
    uint16_t state;
    uint16_t input_mask; // Pins kept HIGH (1) for quasi-bidirectional input protection
} PCF8575_Parameter;

/*** V-Table (Shared in Flash) ***/
typedef const struct {
    void (*set_input_mask)(PCF8575_Parameter* par, uint16_t mask);
    void (*writehbits)(PCF8575_Parameter* par, uint16_t hbits, uint8_t state);
    uint16_t (*readhbits)(PCF8575_Parameter* par, uint16_t hbits);
} PCF8575_Run;

/*** Handler ***/
typedef struct {
    PCF8575_Parameter par;
    PCF8575_Run* run;
} PCF8575_Handler;

PCF8575_Handler pcf8575_enable(uint8_t pcf8575_id, uint8_t twi_prescaler);

#endif
/*** EOF ***/

