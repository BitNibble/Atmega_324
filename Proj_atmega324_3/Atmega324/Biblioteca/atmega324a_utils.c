/********************************************************************
ATMEGA 324A UTILS
Author:   <sergio.salazar.santos@gmail.com>
License:  GNU General Public License
Hardware: Atmega 324A (Compatible with 164A/324A/644A/1284)
Date:	  08122026
********************************************************************/
#include "atmega324a.h"
#include <stdarg.h>

/*****************************/
/****       MACROS        ****/
/*****************************/
#define FTDELAY_SIZE 32
#define TOGGLE_SIZE 16
static unsigned int ft_Delay_Lock[FTDELAY_SIZE] = {0};
static volatile unsigned int ftCounter[FTDELAY_SIZE] = {0};
static volatile uint8_t toggle_flag[TOGGLE_SIZE] = {0};

/*** Local ***/
static uint8_t _size_to_block(uint8_t size_block);
static uint8_t _block_to_size(uint8_t block);
static uint8_t _block_mask(uint8_t size_block, uint8_t Pos);
static uint8_t _mask_pos(uint8_t Msk);
static uint8_t _mask_data(uint8_t Msk, uint8_t data);


/*******************************************************************/
/***************** Procedure and Function definition ***************/
/*******************************************************************/
uint16_t readHLbyte(U_dbyte reg){
	return (reg.par.h << 8) | reg.par.l;
}
uint16_t readLHbyte(U_dbyte reg){
	return (reg.par.l << 8) | reg.par.h;
}
U_dbyte writeHLbyte(uint16_t val){
	U_dbyte reg; reg.par.h = (val >> 8) & 0xFF; reg.par.l = val & 0xFF; return reg;
}
U_dbyte writeLHbyte(uint16_t val){
	U_dbyte reg; reg.par.l = (val >> 8) & 0xFF; reg.par.h = val & 0xFF; return reg;
}
uint16_t swapbyte(uint16_t num){uint16_t tp; tp = (num << 8); return (num >> 8) | tp;}


/*******************************************************************/
/***************** Procedure and Function definition ***************/
/*******************************************************************/
uint16_t BAUDRATEnormal(uint32_t BAUD){uint32_t baudrate = F_CPU/16; baudrate /= BAUD; baudrate -= 1; return (uint16_t) baudrate;}
uint16_t BAUDRATEdouble(uint32_t BAUD){uint32_t baudrate = F_CPU/8; baudrate /= BAUD; baudrate -= 1; return (uint16_t) baudrate;}
uint16_t BAUDRATEsynchronous(uint32_t BAUD){uint32_t baudrate = F_CPU/2; baudrate /= BAUD; baudrate -= 1; return (uint16_t) baudrate;}

void ClockPrescalerSelect(volatile uint8_t prescaler){
	volatile uint8_t sreg;
	dev_atmega324a* device = dev();
	prescaler &= 0x0F;
	sreg = device->cpu->sreg.var;
	device->cpu->sreg.var &= ~(1 << 7);
	device->cpu->clkpr.var = (1 << 7); // CLKPCE = 1
	device->cpu->clkpr.var = prescaler;
	device->cpu->sreg.var = sreg;
}
void MoveInterruptsToBoot(void){
	volatile uint8_t sreg;
	dev_atmega324a* device = dev();
	sreg = device->cpu->sreg.var;
	device->cpu->sreg.var &= ~(1 << 7);
	device->cpu->mcucr.var = (1 << 0); // IVCE = 1
	device->cpu->mcucr.var = (1 << 1); // IVSEL = 1, IVCE = 0
	device->cpu->sreg.var = sreg;
}

/*******************************************************************/
/**************** Procedure and Function definition ****************/
/*******************************************************************/
/*** Helpers ***/
static inline uint8_t _size_to_block(uint8_t size_block) {
	// Use 0xFFU to avoid implicit truncation warnings on uint8_t return
	return (size_block >= BYTE_BITS) ? 0xFFU : (uint8_t)((1U << size_block) - 1U);
}
static inline uint8_t _block_to_size(uint8_t block) {
	// Account for the full bit-width of unsigned int when using __builtin_clz
	const unsigned int uint_bits = sizeof(unsigned int) * BYTE_BITS;
	return block ? (uint8_t)(uint_bits - (unsigned int)__builtin_clz(block)) : 0U;
}
static inline uint8_t _block_mask(uint8_t size_block, uint8_t Pos){
	return _size_to_block(size_block) << (Pos & 7U);
}
uint8_t _mask(uint8_t var, uint8_t Msk){
	return (var & Msk);
}
static inline uint8_t _mask_pos(uint8_t Msk){
	return Msk ? (unsigned int)__builtin_ctz(Msk) : 0U;
}
static inline uint8_t _mask_data(uint8_t Msk, uint8_t data){
	return _mask(data << _mask_pos(Msk), Msk);
}
/*** Tools ***/
uint8_t _block_pos(uint8_t size_block, uint8_t block_n){
	return size_block * block_n;
}
uint8_t _set_bit(uint8_t var, uint8_t Msk){
	return (var | Msk);
}
uint8_t _clear_bit(uint8_t var, uint8_t Msk){
	return (var & ~Msk);
}
// field
uint8_t get_field(uint8_t reg, uint8_t Msk, uint8_t Pos)
{
	return _mask(Msk, reg) >> Pos;
}
void write_field(volatile uint8_t* reg, uint8_t Msk, uint8_t Pos, uint8_t data)
{
	uint8_t tmp = *reg;
	tmp = _clear_bit(tmp, Msk) | _mask((data << Pos), Msk);
	*reg = tmp;
}
void write_encoded(volatile uint8_t* reg, uint8_t Msk, uint8_t ShiftedData)
{
	uint8_t tmp = *reg;
	tmp = _clear_bit(tmp, Msk) | _mask(ShiftedData, Msk);
	*reg = tmp;
}
// block
uint8_t get_block(uint8_t reg, uint8_t size_block, uint8_t Pos)
{
	return get_field(reg, _block_mask(size_block, Pos), Pos);
}
void write_block(volatile uint8_t* reg, uint8_t size_block, uint8_t Pos, uint8_t data)
{
	write_field(reg, _block_mask(size_block, Pos), Pos, data);
}
// bit_block
uint8_t get_bit_block(volatile uint8_t* reg, uint8_t size_block, uint8_t Pos)
{
	uint8_t n = Pos / BYTE_BITS;
	Pos = Pos % BYTE_BITS;
	return get_field(*(reg + n), _block_mask(size_block, Pos), Pos);
}
void write_bit_block(volatile uint8_t* reg, uint8_t size_block, uint8_t Pos, uint8_t data) {
	uint8_t n = Pos / BYTE_BITS;
	Pos = Pos % BYTE_BITS;

	write_field((reg + n), _block_mask(size_block, Pos), Pos, data);
}
/****************************************/
// UNUSED
void Atmega324ASetRegBits( uint8_t* reg, uint8_t n_bits, ... )
{
	uint8_t i;
	if(n_bits > 0 && n_bits <= BYTE_BITS){ // Filter input
		va_list list;
		va_start(list, n_bits);
		for(i = 0; i < n_bits; i++){
			*reg |= (uint8_t)(1 << va_arg(list, int));
		}
		va_end(list);
	}
}
void Atmega324AResetRegBits( uint8_t* reg, uint8_t n_bits, ... )
{
	uint8_t i;
	if(n_bits > 0 && n_bits <= BYTE_BITS){ // Filter input
		va_list list;
		va_start(list, n_bits);
		for(i = 0; i < n_bits; i++){
			*reg &= (uint8_t)~(1 << va_arg(list, int));
		}
		va_end(list);
	}
}
/*** NULL Check ***/
int isPtrNull(void* ptr) {
	return ptr ? 0 : 1; // Returns 1 if NULL, 0 otherwise
}
int isCharPtrFlush(void* ptr) {
	if (ptr == NULL) return 1;
	// Cast the void pointer to a char pointer to dereference it
	return *((unsigned char*)ptr) ? 0 : 1; // Returns 1 if '
}
/*** Miscellaneous***/
void increment(uint16_t* value, uint16_t min, uint16_t max) {
	*value += 1;
	if(*value > max || *value < min){ *value = min; }
}
uint8_t toggle(uint8_t n) {
	if (n < TOGGLE_SIZE) {
		// Safe explicit cast to match volatile uint8_t array operations
		toggle_flag[n] &= (uint8_t)ONE;
		toggle_flag[n] ^= (uint8_t)ONE;
		return toggle_flag[n];
		} else {
		return (uint8_t)ZERO;
	}
}
/*** Fall Through Delay ***/
int ftdelayCycles(uint8_t lock_ID, unsigned int n_cycle, void (*init)(void), void (*term)(void)) {
	int ret = 0;
	if (lock_ID >= FTDELAY_SIZE) return ZERO;

	if (ft_Delay_Lock[lock_ID] != (lock_ID + ONE)) {
		ft_Delay_Lock[lock_ID] = (lock_ID + ONE);
		ftCounter[lock_ID] = (n_cycle > 0U) ? (n_cycle - 1U) : 0;
		if(init){ init(); }
		} else {
		if (ftCounter[lock_ID] > 0U) {
			ftCounter[lock_ID]--;
			} else {
			if(term){ term(); }
			ret = 1; // delay expired
		}
	}
	return ret;
}
void ftdelayReset(uint8_t ID) {
	if (ID >= FTDELAY_SIZE) return;
	ft_Delay_Lock[ID] = 0U;
}
void ftdelayTerm(uint8_t ID) {
	if (ID >= FTDELAY_SIZE) return;
	ft_Delay_Lock[ID] = (ID + ONE);
	ftCounter[ID] = 0;
}

/*** EOF ***/



