/************************************************************************
	ATMEGA 324
Author:   <sergio.salazar.santos@gmail.com>
License:  GNU General Public License
Hardware: Atmega324 by ETT ET-BASE
Date:     04/07/2025
************************************************************************/
#include "atmega324.h"

/*** Local ***/
uint8_t _get_pos(uint8_t size_block, uint8_t block_n);
uint8_t _var_mask(uint8_t var, uint8_t Msk);
uint8_t _var_imask(uint8_t var, uint8_t Msk);
uint8_t _size_to_block(uint8_t size_block);
uint8_t _block_to_size(uint8_t block);
uint8_t _get_mask(uint8_t size_block, uint8_t Pos);
uint8_t _mask_pos(uint8_t Msk);
uint8_t _mask_data(uint8_t Msk, uint8_t data);

/*******************************************************************/
/********************** MAIN HARDWARE LAYER ************************/
/*******************************************************************/
static const dev_atmega324 atmega324_setup = {
	.gpiar = (GPIAR_TypeDef*) 0x001A,
	.ac = (Atmega324AnalogComparator_TypeDef*) 0x0050,
	.adc = (Atmega324AnalogToDigitalConverter_TypeDef*) 0x0078,
	.bootload = (Atmega324BootLoader_TypeDef*) 0x0057,
	.cpu = (Atmega324CPURegister_TypeDef*) 0x003E,
	.eeprom = (Atmega324Eeprom_TypeDef*) 0x003F,
	.exint = (Atmega324ExternalInterrupts_TypeDef*) 0x003B,
	.gpioa = (GPIOA_TypeDef*) 0x0020,
	.gpiob = (GPIOB_TypeDef*) 0x0023,
	.gpioc = (GPIOC_TypeDef*) 0x0026,
	.gpiod = (GPIOD_TypeDef*) 0x0029,
	.jtag = (Atmega324JtagInterface_TypeDef*) 0x0051,
	.spi = (Atmega324SerialPeripherialInterface_TypeDef*) 0x004C,
	.tc1 = (Atmega324TimerCounter1_TypeDef*) 0x0036,
	.tc0 = (Atmega324TimerCounter0_TypeDef*) 0x0035,
	.tc2 = (Atmega324TimerCounter2_TypeDef*) 0x0037,
	.tc3 = (Atmega324TimerCounter3_TypeDef*) 0x0038,
	.twi = (Atmega324TwoWireSerialInterface_TypeDef*) 0x00B8,
	.usart0 = (Atmega324Usart0_TypeDef*) 0x00C0,
	.usart1 = (Atmega324Usart1_TypeDef*) 0x00C8,
	.wdt = (Atmega324WatchdogTimer_TypeDef*) 0x0060,
	.status = (SREG_TypeDef*) 0x5F
};
// Singleton accessor
dev_atmega324* dev(void){ return (dev_atmega324*) &atmega324_setup; }

/*********************************************************************/
/**************** Procedure and Function definition ******************/
/*********************************************************************/
uint16_t readHLbyte(U_word reg){
	return (reg.par.h << 8) | reg.par.l;
}
uint16_t readLHbyte(U_word reg){
	return (reg.par.l << 8) | reg.par.h;
}
U_word writeHLbyte(uint16_t val){
	U_word reg; reg.par.h = (val >> 8) & 0xFF; reg.par.l = val & 0xFF; return reg;
}
U_word writeLHbyte(uint16_t val){
	U_word reg; reg.par.l = (val >> 8) & 0xFF; reg.par.h = val & 0xFF; return reg;
}
uint16_t SwapByte(uint16_t num){uint16_t tp; tp = (num << 8); return (num >> 8) | tp;}

/*********************************************************************/
/**************** Procedure and Function definition ******************/
/*********************************************************************/
uint16_t BAUDRATEnormal(uint32_t BAUD){uint32_t baudrate = F_CPU/16; baudrate /= BAUD; baudrate -= 1; return (uint16_t) baudrate;}
uint16_t BAUDRATEdouble(uint32_t BAUD){uint32_t baudrate = F_CPU/8; baudrate /= BAUD; baudrate -= 1; return (uint16_t) baudrate;}
uint16_t BAUDRATEsynchronous(uint32_t BAUD){uint32_t baudrate = F_CPU/2; baudrate /= BAUD; baudrate -= 1; return (uint16_t) baudrate;}

/*********************************************************************/
/**************** Procedure and Function definition ******************/
/*********************************************************************/
inline uint8_t Msk_Pos(uint8_t Msk){
	uint8_t Pos = 0;
	if( Msk ){
		for( ; !(Msk & 1); Msk >>= 1, Pos++ );
	}
	return Pos;
}
/*** SUB Tools ***/
inline uint8_t _get_pos(uint8_t size_block, uint8_t block_n){
	return size_block * block_n;
}
inline uint8_t _var_mask(uint8_t var, uint8_t Msk){
	return (var & Msk);
}
inline uint8_t _var_imask(uint8_t var, uint8_t Msk){
	return (var & ~Msk);
}
inline uint8_t _size_to_block(uint8_t size_block){
	return (size_block >= BYTE_BITS) ? 0xFFU : ((1U << size_block) - 1);
}
inline uint8_t _block_to_size(uint8_t block) {
	return block ? ((unsigned int)BYTE_BITS - __builtin_clz(block)) : 0U;
}
inline uint8_t _get_mask(uint8_t size_block, uint8_t Pos){
	return _size_to_block(size_block) << Pos;
}
inline uint8_t _mask_pos(uint8_t Msk){
	return Msk ? (unsigned int)__builtin_ctz(Msk) : 0U;
}
inline uint8_t _mask_data(uint8_t Msk, uint8_t data){
	return _var_mask(data << _mask_pos(Msk), Msk);
}
// --- Generic helpers ---
inline uint8_t reg_get(uint8_t reg, uint8_t Msk){
	return _var_mask(reg, Msk) >> _mask_pos(Msk);
}

inline void reg_set(volatile uint8_t *reg, uint8_t Msk, uint8_t data){
	*reg = _var_imask(*reg, Msk) | _mask_data(Msk, data);
}
/*** Tools ***/
void set_reg(volatile uint8_t* reg, uint8_t hbits){
	*reg |= hbits;
}
void clear_reg(volatile uint8_t* reg, uint8_t hbits){
	*reg &= ~hbits;
}
inline uint8_t get_reg_Msk_Pos(uint8_t reg, uint8_t Msk, uint8_t Pos)
{
	return _var_mask(reg, Msk) >> Pos;
}
inline void write_reg_Msk_Pos(volatile uint8_t* reg, uint8_t Msk, uint8_t Pos, uint8_t data)
{
	uint8_t value = _var_imask(*reg, Msk);
	data = _var_mask((data << Pos), Msk); value |= data; *reg = value;
}
inline void set_reg_Msk_Pos(volatile uint8_t* reg, uint8_t Msk, uint8_t Pos, uint8_t data)
{
	data = _var_mask((data << Pos), Msk); clear_reg(reg, Msk); set_reg(reg, data);
}
uint8_t get_reg_Msk(uint8_t reg, uint8_t Msk)
{
	return get_reg_Msk_Pos(reg, Msk, _mask_pos(Msk));
}
void write_reg_Msk(volatile uint8_t* reg, uint8_t Msk, uint8_t data)
{
	write_reg_Msk_Pos(reg, Msk, _mask_pos(Msk), data);
}
void set_reg_Msk(volatile uint8_t* reg, uint8_t Msk, uint8_t data)
{
	set_reg_Msk_Pos(reg, Msk, _mask_pos(Msk), data);
}
uint8_t get_reg_block(uint8_t reg, uint8_t size_block, uint8_t Pos)
{
	return get_reg_Msk_Pos(reg, _get_mask(size_block, Pos), Pos);
}
void write_reg_block(volatile uint8_t* reg, uint8_t size_block, uint8_t Pos, uint8_t data)
{
	write_reg_Msk_Pos(reg, _get_mask(size_block, Pos), Pos, data);
}
void set_reg_block(volatile uint8_t* reg, uint8_t size_block, uint8_t Pos, uint8_t data)
{
	set_reg_Msk_Pos(reg, _get_mask(size_block, Pos), Pos, data);
}
uint8_t get_bit_block(volatile uint8_t* reg, uint8_t size_block, uint8_t Pos)
{
	uint16_t n = Pos / BYTE_BITS; Pos = Pos % BYTE_BITS;
	return get_reg_Msk_Pos((uint8_t)*(reg + n), _get_mask(size_block, Pos), Pos);
}
void set_bit_block(volatile uint8_t* reg, uint8_t size_block, uint8_t Pos, uint8_t data)
{
	uint16_t n = Pos / BYTE_BITS; Pos = Pos % BYTE_BITS;
	set_reg_Msk_Pos((reg + n), _get_mask(size_block, Pos), Pos, data);
}

/*********************************************************************/
/**************** Procedure and Function definition ******************/
/*********************************************************************/
int isPtrNull(void* ptr) {
	return ptr ? 0 : 1; // Returns 1 if NULL, 0 otherwise
}
int isCharPtrFlush(void* ptr) {
	if (ptr == NULL) return 1;
	// Cast the void pointer to a char pointer to dereference it
	return *((unsigned char*)ptr) ? 0 : 1; // Returns 1 if '\0', 0 otherwise
}

/*** EOF ***/

