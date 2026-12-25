/********************************************************************
ATMEGA 324A
Author:   <sergio.salazar.santos@gmail.com>
License:  GNU General Public License
Hardware: Atmega 324A (Compatible with 164A/324A/644A/1284)
Date:     25122026 (updated)
********************************************************************/
#ifndef _ATMEGA324A_H_
#define _ATMEGA324A_H_

#ifndef F_CPU
#define F_CPU 16000000UL
#endif

#define SRAMSTART 0x0100U
#define SRAMEND   0x08FFU

#include <avr/io.h>
#include "atmega324a_dev.h"
#include "atmega324a_irq.h"
#include <avr/boot.h>
#include <avr/fuse.h>
#include <avr/wdt.h>
#include <avr/eeprom.h>
#include <avr/pgmspace.h>
#include <avr/sleep.h>
#include <util/atomic.h>
#include <util/delay.h>

#ifndef SET_REG
#define SET_REG(REG, HBITS)    ((REG) |= (HBITS))
#endif
#ifndef CLEAR_REG
#define CLEAR_REG(REG, HBITS)  ((REG) &= (uint8_t)~(HBITS))
#endif
#ifndef READ_BIT
#define READ_BIT(REG, BIT)     (((REG) >> (BIT)) & 1U)
#endif
#ifndef TOGGLE_REG
#define TOGGLE_REG(REG, HBITS) ((REG) ^= (HBITS))
#endif
/* Write-1-to-Clear (W1C): clears only the bits set in MASK without RMW hazards */
#ifndef CLEAR_W1C_FLAG
#define CLEAR_W1C_FLAG(REG, MASK) ((REG) = (uint8_t)(MASK))
#endif

uint16_t readHLbyte(U_dbyte reg);
uint16_t readLHbyte(U_dbyte reg);
U_dbyte writeHLbyte(uint16_t val);
U_dbyte writeLHbyte(uint16_t val);
uint16_t swapbyte(uint16_t num);

uint16_t BAUDRATEnormal(uint32_t BAUD);
uint16_t BAUDRATEdouble(uint32_t BAUD);
uint16_t BAUDRATEsynchronous(uint32_t BAUD);

void ClockPrescalerSelect(uint8_t prescaler);
void MoveInterruptsToBoot(void);

uint8_t _block_pos(uint8_t size_block, uint8_t block_n);
uint8_t _mask(uint8_t var, uint8_t msk);
uint8_t _set_bit(uint8_t var, uint8_t msk);
uint8_t _clear_bit(uint8_t var, uint8_t msk);
uint8_t get_field(uint8_t reg, uint8_t msk, uint8_t pos);
void write_field(volatile uint8_t *reg, uint8_t msk, uint8_t pos, uint8_t data);
void write_encoded(volatile uint8_t *reg, uint8_t msk, uint8_t shifted_data);
uint8_t get_block(uint8_t reg, uint8_t size_block, uint8_t pos);
void write_block(volatile uint8_t *reg, uint8_t size_block, uint8_t pos, uint8_t data);
uint8_t get_bit_block(volatile uint8_t *reg, uint8_t size_block, uint8_t pos);
void write_bit_block(volatile uint8_t *reg, uint8_t size_block, uint8_t pos, uint8_t data);

void Atmega324ASetRegBits(volatile uint8_t *reg, uint8_t n_bits, ...);
void Atmega324AResetRegBits(volatile uint8_t *reg, uint8_t n_bits, ...);

int isPtrNull(const void *ptr);
int isCharPtrFlush(const void *ptr);

void increment(uint16_t *value, uint16_t min, uint16_t max);
uint8_t toggle(uint8_t n);

int ftdelayCycles(uint8_t lock_ID, unsigned int n_cycle, void (*init)(void), void (*term)(void));
void ftdelayReset(uint8_t ID);
void ftdelayTerm(uint8_t ID);

#endif
/*** EOF ***/

