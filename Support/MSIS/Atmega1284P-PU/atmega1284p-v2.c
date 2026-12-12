/********************************************************************
	ATMEGA 1284P
Author:   <sergio.salazar.santos@gmail.com>
License:  GNU General Public License
Hardware: Atmega 1284P (Compatible with 164A/324A/644A/1284P)
Update:	  12122026
********************************************************************/
#include "atmega1284p.h"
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
/********************** MAIN HARDWARE LAYER ************************/
/*******************************************************************/
#if defined(_ATMEGA1284P_INSTANCE_H_)

static dev_atmega1284p atmega1284p_setup = {
	// Indirect Address Register
	.gpiar = (Atmega1284P_GPIAR*) 0x001A,
	// Analog Comparator (AC)
	.ac = (Atmega1284P_AnalogComparator*) 0x0050,
	// Analog to Digital Converter (ADC)
	.adc = (Atmega1284P_AnalogToDigitalConverter*) 0x0078,
	// Boot loader (BOOT_LOAD)
	.bootload = (Atmega1284P_BootLoader*) 0x0057,
	// CPU Register (CPU)
	.cpu = (Atmega1284P_CPURegister*) 0x003E,
	// EEPROM (EEPROM)
	.eeprom = (Atmega1284P_Eeprom*) 0x003F,
	// External Interrupts (EXINT)
	.exint = (Atmega1284P_ExternalInterrupt*) 0x003B,
	// I/O Port (PORTA)
	.gpioa = (Atmega1284P_PORTA*) 0x0020,
	// I/O Port (PORTB)
	.gpiob = (Atmega1284P_PORTB*) 0x0023,
	// I/O Port (PORTC)
	.gpioc = (Atmega1284P_PORTC*) 0x0026,
	// I/O Port (PORTD)
	.gpiod = (Atmega1284P_PORTD*) 0x0029,
	// JTAG Interface (JTAG)
	.jtag = (Atmega1284P_JtagInterface*) 0x0051,
	// Other Registers (MISC)
	.misc = (Atmega1284P_OtherRegister*) 0x0043,
	// Serial Peripheral Interface (SPI)
	.spi = (Atmega1284P_SerialPeripheralInterface*) 0x004C,
	// Timer/Counter, 16-bit (TC1)
	.tc1 = (Atmega1284P_TimerCounter1*) 0x0036,
	// Timer/Counter, 8-bit A sync (TC2)
	.tc2 = (Atmega1284P_TimerCounter2*) 0x0037,
	// Timer/Counter, 8-bit (TC0)
	.tc0 = (Atmega1284P_TimerCounter0*) 0x0035,
	// Timer/Counter, 16-bit (TC3)
	.tc3 = (Atmega1284P_TimerCounter3*) 0x0038,
	// Two Wire Serial Interface (TWI)
	.twi = (Atmega1284P_TwoWireSerialInterface*) 0x00B8,
	// USART (USART0)
	.usart0 = (Atmega1284P_Usart0*) 0x00C0,
	// USART (USART1)
	.usart1 = (Atmega1284P_Usart1*) 0x00C8,
	// Watchdog Timer (WDT)
	.wdt = (Atmega1284P_WatchdogTimer*) 0x0060
};

dev_atmega1284p* dev(void){ return (dev_atmega1284p*) &atmega1284p_setup; }

#endif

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

#if defined(_ATMEGA1284P_INSTANCE_H_)

void ClockPrescalerSelect(volatile uint8_t prescaler){
	volatile uint8_t sreg;
	prescaler &= 0x0F;
	sreg = atmega1284p_setup.cpu->sreg.var;
	atmega1284p_setup.cpu->sreg.var &= ~(1 << 7);
	atmega1284p_setup.cpu->clkpr.var = (1 << 7); // CLKPCE = 1
	atmega1284p_setup.cpu->clkpr.var = prescaler;
	atmega1284p_setup.cpu->sreg.var = sreg;
}
void MoveInterruptsToBoot(void){
	volatile uint8_t sreg;
	sreg = atmega1284p_setup.cpu->sreg.var;
	atmega1284p_setup.cpu->sreg.var &= ~(1 << 7);
	atmega1284p_setup.cpu->mcucr.var = (1 << 0); // IVCE = 1
	atmega1284p_setup.cpu->mcucr.var = (1 << 1); // IVSEL = 1, IVCE = 0
	atmega1284p_setup.cpu->sreg.var = sreg;
}

/*******************************************************************/
/********* Extended Memory Access (EEPROM 4KB & Flash 128KB) *******/
/*******************************************************************/
void setRampZ(uint8_t page){
	atmega1284p_setup.cpu->rampz.par.rampz0 = (page & 0x01U);
}

uint8_t getRampZ(void){
	return atmega1284p_setup.cpu->rampz.par.rampz0;
}

uint8_t readFlashByteFar(uint32_t addr){
	uint8_t result;
	uint8_t sreg = atmega1284p_setup.cpu->sreg.var;
	uint8_t saved_rampz = atmega1284p_setup.cpu->rampz.var;
	uint16_t z_addr = (uint16_t)(addr & 0xFFFFUL);

	atmega1284p_setup.cpu->sreg.var &= ~(1U << 7);
	atmega1284p_setup.cpu->rampz.par.rampz0 = (uint8_t)((addr >> 16) & 0x01UL);

	__asm__ __volatile__ (
		"elpm %0, Z" "\n\t"
		: "=r" (result)
		: "z" (z_addr)
	);

	atmega1284p_setup.cpu->rampz.var = saved_rampz;
	atmega1284p_setup.cpu->sreg.var = sreg;
	return result;
}

uint16_t readFlashWordFar(uint32_t addr){
	uint16_t low = (uint16_t)readFlashByteFar(addr);
	uint16_t high = (uint16_t)readFlashByteFar(addr + 1UL);
	return (high << 8) | low;
}

void readFlashBlockFar(uint32_t addr, uint8_t* buf, uint16_t len){
	if(!buf || len == 0U) return;

	uint8_t sreg = atmega1284p_setup.cpu->sreg.var;
	uint8_t saved_rampz = atmega1284p_setup.cpu->rampz.var;

	atmega1284p_setup.cpu->sreg.var &= ~(1U << 7);
	for(uint16_t i = 0U; i < len; i++){
		uint32_t cur = addr + i;
		uint16_t z_addr = (uint16_t)(cur & 0xFFFFUL);
		uint8_t byte_val;

		atmega1284p_setup.cpu->rampz.par.rampz0 = (uint8_t)((cur >> 16) & 0x01UL);
		__asm__ __volatile__ (
			"elpm %0, Z" "\n\t"
			: "=r" (byte_val)
			: "z" (z_addr)
		);
		buf[i] = byte_val;
	}

	atmega1284p_setup.cpu->rampz.var = saved_rampz;
	atmega1284p_setup.cpu->sreg.var = sreg;
}

uint8_t eepromReadByte(uint16_t addr){
	addr &= E2END_1284P;
	while(atmega1284p_setup.eeprom->eecr.par.eepe);
	while(atmega1284p_setup.bootload->spmcsr.par.spmen);

	atmega1284p_setup.eeprom->eear.var = addr;
	atmega1284p_setup.eeprom->eecr.par.eere = 1U;
	return atmega1284p_setup.eeprom->eedr.var;
}

void eepromWriteByte(uint16_t addr, uint8_t data){
	uint8_t sreg = atmega1284p_setup.cpu->sreg.var;
	addr &= E2END_1284P;

	while(atmega1284p_setup.eeprom->eecr.par.eepe);
	while(atmega1284p_setup.bootload->spmcsr.par.spmen);

	atmega1284p_setup.cpu->sreg.var &= ~(1U << 7);
	atmega1284p_setup.eeprom->eear.var = addr;
	atmega1284p_setup.eeprom->eedr.var = data;
	// Atomic Master Write Enable followed within 4 clock cycles by Write Enable
	atmega1284p_setup.eeprom->eecr.var = (1U << 2); // EEMPE = 1, EEPE = 0, EEPM = 0 (Erase+Write)
	atmega1284p_setup.eeprom->eecr.var = (1U << 2) | (1U << 1); // EEMPE = 1, EEPE = 1
	atmega1284p_setup.cpu->sreg.var = sreg;
}

void eepromUpdateByte(uint16_t addr, uint8_t data){
	if(eepromReadByte(addr) != data){
		eepromWriteByte(addr, data);
	}
}

uint16_t eepromReadWord(uint16_t addr){
	uint16_t low = (uint16_t)eepromReadByte(addr);
	uint16_t high = (uint16_t)eepromReadByte(addr + 1U);
	return (high << 8) | low;
}

void eepromWriteWord(uint16_t addr, uint16_t data){
	eepromUpdateByte(addr, (uint8_t)(data & 0xFFU));
	eepromUpdateByte(addr + 1U, (uint8_t)((data >> 8) & 0xFFU));
}

void eepromReadBlock(uint16_t addr, uint8_t* buf, uint16_t len){
	if(!buf) return;
	for(uint16_t i = 0U; i < len; i++){
		buf[i] = eepromReadByte(addr + i);
	}
}

void eepromWriteBlock(uint16_t addr, const uint8_t* buf, uint16_t len){
	if(!buf) return;
	for(uint16_t i = 0U; i < len; i++){
		eepromUpdateByte(addr + i, buf[i]);
	}
}

#endif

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
void Atmega1284PSetRegBits( uint8_t* reg, uint8_t n_bits, ... )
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
void Atmega1284PResetRegBits( uint8_t* reg, uint8_t n_bits, ... )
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
	return *((unsigned char*)ptr) ? 0 : 1; // Returns 1 if ' ', 0 otherwise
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
