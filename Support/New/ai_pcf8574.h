/**********************************************************************
    PCF8574 (8-Bit Quasi-Bidirectional I2C GPIO Expander)
Author:   <sergio.salazar.santos@gmail.com>
License:  GNU General Public License
Hardware: Atmega324A (TWI / I2C)
Date:     10/12/2026
**********************************************************************/
#ifndef _PCF8574_H_
	#define _PCF8574_H_

/*** Library ***/
#include "atmega324a.h"
#include "atmega324a_twi.h"

/*** Constant & Macro ***/
#ifndef HIGH
	#define HIGH 0xFF
#endif
#ifndef LOW
	#define LOW  0x00
#endif

#define PCF8574_BASE_ADDRESS   0x20 // PCF8574 / PCF8574T (0x20..0x27)
#define PCF8574A_BASE_ADDRESS  0x38 // PCF8574A (0x38..0x3F)

/*** Parameter ***/
typedef struct {
    TWI_Handler* twi;
    uint8_t pcf8574_id;
    uint8_t state;
    uint8_t input_mask; // Pins kept HIGH (1) for quasi-bidirectional input protection
} PCF8574_Parameter;

/*** V-Table (Shared in Flash) ***/
typedef const struct {
    void (*set_input_mask)(PCF8574_Parameter* par, uint8_t mask);
    void (*writebyte)(PCF8574_Parameter* par, uint8_t value);
    uint8_t (*readbyte)(PCF8574_Parameter* par);
    void (*writebits)(PCF8574_Parameter* par, uint8_t bits, uint8_t state);
    uint8_t (*readbits)(PCF8574_Parameter* par, uint8_t bits);
    void (*togglebits)(PCF8574_Parameter* par, uint8_t bits);
} PCF8574_Run;

/*** Handler ***/
typedef struct {
    PCF8574_Parameter par;
    PCF8574_Run* run;
} PCF8574_Handle;

PCF8574_Handle pcf8574_enable(uint8_t pcf8574_id, uint8_t twi_prescaler);

#endif
/*** EOF ***/

