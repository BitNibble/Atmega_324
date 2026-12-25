/********************************************************************
ATMEGA 324A UTILS
Author:   <sergio.salazar.santos@gmail.com>
License:  GNU General Public License
Hardware: Atmega 324A (Compatible with 164A/324A/644A/1284)
Date:     25122026 (updated)
********************************************************************/
#include "atmega324a.h"
#include <stdarg.h>
#include <util/atomic.h>

#define FTDELAY_SIZE 32U
#define TOGGLE_SIZE  16U

static unsigned int ft_Delay_Lock[FTDELAY_SIZE] = {0};
static volatile unsigned int ftCounter[FTDELAY_SIZE] = {0};
static volatile uint8_t toggle_flag[TOGGLE_SIZE] = {0};

uint16_t readHLbyte(U_dbyte reg)  { return (uint16_t)((reg.par.h << 8) | reg.par.l); }
uint16_t readLHbyte(U_dbyte reg)  { return (uint16_t)((reg.par.l << 8) | reg.par.h); }
U_dbyte writeHLbyte(uint16_t val) { U_dbyte r = { .par = { .l = (uint8_t)val, .h = (uint8_t)(val >> 8) } }; return r; }
U_dbyte writeLHbyte(uint16_t val) { U_dbyte r = { .par = { .l = (uint8_t)(val >> 8), .h = (uint8_t)val } }; return r; }
uint16_t swapbyte(uint16_t num)   { return (uint16_t)((num >> 8) | (num << 8)); }

uint16_t BAUDRATEnormal(uint32_t BAUD)      { return (uint16_t)((F_CPU / (16UL * BAUD)) - 1UL); }
uint16_t BAUDRATEdouble(uint32_t BAUD)      { return (uint16_t)((F_CPU / (8UL  * BAUD)) - 1UL); }
uint16_t BAUDRATEsynchronous(uint32_t BAUD) { return (uint16_t)((F_CPU / (2UL  * BAUD)) - 1UL); }

void ClockPrescalerSelect(uint8_t prescaler) {
	const dev_atmega324a *device = dev();
	prescaler &= 0x0FU;
	ATOMIC_BLOCK(ATOMIC_RESTORESTATE) {
		device->cpu->clkpr.var = (1U << 7);
		device->cpu->clkpr.var = prescaler;
	}
}

void MoveInterruptsToBoot(void) {
	const dev_atmega324a *device = dev();
	ATOMIC_BLOCK(ATOMIC_RESTORESTATE) {
		device->cpu->mcucr.var = (1U << 0);
		device->cpu->mcucr.var = (1U << 1);
	}
}

static inline uint8_t _size_to_block(uint8_t size_block) {
	return (size_block >= BYTE_BITS) ? 0xFFU : (uint8_t)((1U << size_block) - 1U);
}
static inline uint8_t _block_mask(uint8_t size_block, uint8_t pos) {
	return (uint8_t)(_size_to_block(size_block) << (pos & 7U));
}

uint8_t _block_pos(uint8_t size_block, uint8_t block_n) { return (uint8_t)(size_block * block_n); }
uint8_t _mask(uint8_t var, uint8_t msk)                  { return (uint8_t)(var & msk); }
uint8_t _set_bit(uint8_t var, uint8_t msk)               { return (uint8_t)(var | msk); }
uint8_t _clear_bit(uint8_t var, uint8_t msk)             { return (uint8_t)(var & (uint8_t)~msk); }

uint8_t get_field(uint8_t reg, uint8_t msk, uint8_t pos) {
	return (uint8_t)((reg & msk) >> pos);
}
void write_field(volatile uint8_t *reg, uint8_t msk, uint8_t pos, uint8_t data) {
	uint8_t tmp = *reg;
	tmp = (uint8_t)((tmp & (uint8_t)~msk) | ((uint8_t)(data << pos) & msk));
	*reg = tmp;
}
void write_encoded(volatile uint8_t *reg, uint8_t msk, uint8_t shifted_data) {
	uint8_t tmp = *reg;
	tmp = (uint8_t)((tmp & (uint8_t)~msk) | (shifted_data & msk));
	*reg = tmp;
}
uint8_t get_block(uint8_t reg, uint8_t size_block, uint8_t pos) {
	return get_field(reg, _block_mask(size_block, pos), pos);
}
void write_block(volatile uint8_t *reg, uint8_t size_block, uint8_t pos, uint8_t data) {
	write_field(reg, _block_mask(size_block, pos), pos, data);
}
uint8_t get_bit_block(volatile uint8_t *reg, uint8_t size_block, uint8_t pos) {
	uint8_t n = (uint8_t)(pos / BYTE_BITS);
	pos = (uint8_t)(pos % BYTE_BITS);
	return get_field(*(reg + n), _block_mask(size_block, pos), pos);
}
void write_bit_block(volatile uint8_t *reg, uint8_t size_block, uint8_t pos, uint8_t data) {
	uint8_t n = (uint8_t)(pos / BYTE_BITS);
	pos = (uint8_t)(pos % BYTE_BITS);
	write_field((reg + n), _block_mask(size_block, pos), pos, data);
}

void Atmega324ASetRegBits(volatile uint8_t *reg, uint8_t n_bits, ...) {
	if (!reg || n_bits == 0U || n_bits > BYTE_BITS) return;
	va_list list;
	va_start(list, n_bits);
	for (uint8_t i = 0U; i < n_bits; i++) {
		uint8_t bit = (uint8_t)va_arg(list, int);
		if (bit < BYTE_BITS) *reg |= (uint8_t)(1U << bit);
	}
	va_end(list);
}

void Atmega324AResetRegBits(volatile uint8_t *reg, uint8_t n_bits, ...) {
	if (!reg || n_bits == 0U || n_bits > BYTE_BITS) return;
	va_list list;
	va_start(list, n_bits);
	for (uint8_t i = 0U; i < n_bits; i++) {
		uint8_t bit = (uint8_t)va_arg(list, int);
		if (bit < BYTE_BITS) *reg &= (uint8_t)~(uint8_t)(1U << bit);
	}
	va_end(list);
}

int isPtrNull(const void *ptr) { return ptr == NULL ? 1 : 0; }
int isCharPtrFlush(const void *ptr) {
	if (ptr == NULL) return 1;
	return (*(const unsigned char *)ptr == 0U) ? 1 : 0;
}

void increment(uint16_t *value, uint16_t min, uint16_t max) {
	if (!value) return;
	if (*value < min || *value >= max) *value = min;
	else *value += 1U;
}

uint8_t toggle(uint8_t n) {
	if (n >= TOGGLE_SIZE) return 0U;
	toggle_flag[n] = (uint8_t)((toggle_flag[n] & 1U) ^ 1U);
	return toggle_flag[n];
}

int ftdelayCycles(uint8_t lock_ID, unsigned int n_cycle, void (*init)(void), void (*term)(void)) {
	if (lock_ID >= FTDELAY_SIZE) return 0;
	if (ft_Delay_Lock[lock_ID] != (unsigned int)(lock_ID + 1U)) {
		ft_Delay_Lock[lock_ID] = (unsigned int)(lock_ID + 1U);
		ftCounter[lock_ID] = (n_cycle > 0U) ? (n_cycle - 1U) : 0U;
		if (init) init();
		return 0;
	}
	if (ftCounter[lock_ID] > 0U) {
		ftCounter[lock_ID]--;
		return 0;
	}
	if (term) term();
	return 1;
}

void ftdelayReset(uint8_t ID) { if (ID < FTDELAY_SIZE) ft_Delay_Lock[ID] = 0U; }
void ftdelayTerm(uint8_t ID)  {
	if (ID < FTDELAY_SIZE) {
		ft_Delay_Lock[ID] = (unsigned int)(ID + 1U);
		ftCounter[ID] = 0U;
	}
}

/*** EOF ***/

