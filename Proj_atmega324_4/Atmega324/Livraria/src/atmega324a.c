/********************************************************************
	ATMEGA 324A
Author:   <sergio.salazar.santos@gmail.com>
License:  GNU General Public License
Hardware: Atmega 324A (Compatible with 164A/324A/644A/1284)
Update:	  08122026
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
#if defined(_ATMEGA324A_INSTANCE_H_)

static dev_atmega324a atmega324a_setup = {
	// Indirect Address Register
	.gpiar = (Atmega324A_GPIAR*) 0x001A,
	// Analog Comparator (AC)
	.ac = (Atmega324A_AnalogComparator*) 0x0050,
	// Analog to Digital Converter (ADC)
	.adc = (Atmega324A_AnalogToDigitalConverter*) 0x0078,
	// Boot loader (BOOT_LOAD)
	.bootload = (Atmega324A_BootLoader*) 0x0057,
	// CPU Register (CPU)
	.cpu = (Atmega324A_CPURegister*) 0x003E,
	// EEPROM (EEPROM)
	.eeprom = (Atmega324A_Eeprom*) 0x003F,
	// External Interrupts (EXINT)
	.exint = (Atmega324A_ExternalInterrupt*) 0x003B,
	// I/O Port (PORTA)
	.gpioa = (Atmega324A_PORTA*) 0x0020,
	// I/O Port (PORTB)
	.gpiob = (Atmega324A_PORTB*) 0x0023,
	// I/O Port (PORTC)
	.gpioc = (Atmega324A_PORTC*) 0x0026,
	// I/O Port (PORTD)
	.gpiod = (Atmega324A_PORTD*) 0x0029,
	// JTAG Interface (JTAG)
	.jtag = (Atmega324A_JtagInterface*) 0x0051,
	// Other Registers (MISC)
	.misc = (Atmega324A_OtherRegister*) 0x0043,
	// Serial Peripheral Interface (SPI)
	.spi = (Atmega324A_SerialPeripheralInterface*) 0x004C,
	// Timer/Counter, 16-bit (TC1)
	.tc1 = (Atmega324A_TimerCounter1*) 0x0036,
	// Timer/Counter, 8-bit A sync (TC2)
	.tc2 = (Atmega324A_TimerCounter2*) 0x0037,
	// Timer/Counter, 8-bit (TC0)
	.tc0 = (Atmega324A_TimerCounter0*) 0x0035,
	// Two Wire Serial Interface (TWI)
	.twi = (Atmega324A_TwoWireSerialInterface*) 0x00B8,
	// USART (USART0)
	.usart0 = (Atmega324A_Usart0*) 0x00C0,
	// USART (USART1)
	.usart1 = (Atmega324A_Usart1*) 0x00C8,
	// Watchdog Timer (WDT)
	.wdt = (Atmega324A_WatchdogTimer*) 0x0060
};

dev_atmega324a* dev(void){ return (dev_atmega324a*) &atmega324a_setup; }

#endif

/*******************************************************************/
/***************** Procedure and Function definition ***************/
/*******************************************************************/
uint16_t readHLbyte(U_word reg){
	return (reg.par.h.var << 8) | reg.par.l.var;
}
uint16_t readLHbyte(U_word reg){
	return (reg.par.l.var << 8) | reg.par.h.var;
}
U_word writeHLbyte(uint16_t val){
	U_word reg; reg.par.h.var = (val >> 8) & 0xFF; reg.par.l.var = val & 0xFF; return reg;
}
U_word writeLHbyte(uint16_t val){
	U_word reg; reg.par.l.var = (val >> 8) & 0xFF; reg.par.h.var = val & 0xFF; return reg;
}
uint16_t swapbyte(uint16_t num){uint16_t tp; tp = (num << 8); return (num >> 8) | tp;}


/*******************************************************************/
/***************** Procedure and Function definition ***************/
/*******************************************************************/
uint16_t BAUDRATEnormal(uint32_t BAUD){uint32_t baudrate = F_CPU/16; baudrate /= BAUD; baudrate -= 1; return (uint16_t) baudrate;}
uint16_t BAUDRATEdouble(uint32_t BAUD){uint32_t baudrate = F_CPU/8; baudrate /= BAUD; baudrate -= 1; return (uint16_t) baudrate;}
uint16_t BAUDRATEsynchronous(uint32_t BAUD){uint32_t baudrate = F_CPU/2; baudrate /= BAUD; baudrate -= 1; return (uint16_t) baudrate;}
#if defined(_ATMEGA324A_INSTANCE_H_)

void ClockPrescalerSelect(volatile uint8_t prescaler){
	volatile uint8_t sreg;
	prescaler &= 0x0F;
	sreg = atmega324a_setup.cpu->sreg.var;
	atmega324a_setup.cpu->sreg.var &= ~(1 << 7);
	atmega324a_setup.cpu->clkpr.var = (1 << 7); // CLKPCE = 1
	atmega324a_setup.cpu->clkpr.var = prescaler;
	atmega324a_setup.cpu->sreg.var = sreg;
}
void MoveInterruptsToBoot(void){
	volatile uint8_t sreg;
	sreg = atmega324a_setup.cpu->sreg.var;
	atmega324a_setup.cpu->sreg.var &= ~(1 << 7);
	atmega324a_setup.cpu->mcucr.var = (1 << 0); // IVCE = 1
	atmega324a_setup.cpu->mcucr.var = (1 << 1); // IVSEL = 1, IVCE = 0
	atmega324a_setup.cpu->sreg.var = sreg;
}

#endif

/*******************************************************************/
/**************** Procedure and Function definition ****************/
/*******************************************************************/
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
	return *((unsigned char*)ptr) ? 0 : 1; // Returns 1 if ' ', 0 otherwise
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

