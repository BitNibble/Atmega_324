/**********************************************************************
	LCD
Author:   <sergio.salazar.santos@gmail.com>
License:  GNU General Public License
Hardware: all
Date:     29122025              
**********************************************************************/
/*** Library ***/
#include "lcd0.h"
#include <avr/interrupt.h>
#include <util/delay.h>
#include <stdio.h>

/*** Constant & Macro ***/
// CMD RS
#define INST 0
#define DATA 1

/*** Variable ***/
volatile uint8_t *lcd0_DDR;
volatile uint8_t *lcd0_PIN;
volatile uint8_t *lcd0_PORT;
uint8_t lcd0_detect;

static const uint8_t row_offset[] = { 0x00, 0x40, 0x14, 0x54 };

typedef struct {
	uint8_t row;
	uint8_t col;
} LCDx_Pos;

/*** Procedure & Function declaration ***/
void LCD0_inic(void);
void LCD0_write(char c, unsigned short D_I);
char LCD0_read(unsigned short D_I);
uint8_t LCD0_BF(void);
uint8_t LCD0_putch(char c);
char LCD0_getch(void);
void LCD0_string(const char* s); // RAW
void LCD0_string_size(const char* s, uint8_t size); // RAW
void LCD0_hspace(uint8_t n);
void LCD0_clear(void);
void LCD0_gotoxy(unsigned int y, unsigned int x);
void LCD0_reboot(void);

/*** Inline Procedure & Function definition ***/
static inline void lcd_set_reg(volatile uint8_t* reg, uint8_t hbits){
	*reg |= hbits;
}
static inline void lcd_clear_reg(volatile uint8_t* reg, uint8_t hbits){
	*reg &= ~hbits;
}
static inline void lcd0_en_set(void)
{
	lcd_set_reg(lcd0_PORT, (1 << EN));
}
static inline void lcd0_en_clear(void)
{
	lcd_clear_reg(lcd0_PORT, (1 << EN));
}
static inline void lcd0_en_pulse(void)
{
	//_delay_us(1); // data setup
	lcd0_en_set();
	//_delay_us(2); // EN high width ? 450 ns
	lcd0_en_clear();
	//_delay_us(1); // data hold
}
static inline void lcd0_rw_set(void)
{
	lcd_set_reg(lcd0_PORT, (1 << RW));
}
static inline void lcd0_rw_clear(void)
{
	lcd_clear_reg(lcd0_PORT, (1 << RW));
}
static inline void lcd0_rs_set(void)
{
	lcd_set_reg(lcd0_PORT, (1 << RS));
}
static inline void lcd0_rs_clear(void)
{
	lcd_clear_reg(lcd0_PORT, (1 << RS));
}
static inline void lcd0_data_ddr_set(void)
{
	lcd_set_reg(lcd0_DDR, (1 << DB4) | (1 << DB5) | (1 << DB6) | (1 << DB7));
}
static inline void lcd0_data_ddr_clear(void)
{
	lcd_clear_reg(lcd0_DDR, (1 << DB4) | (1 << DB5) | (1 << DB6) | (1 << DB7));
}
static inline void lcd0_data_set(void)
{
	lcd_set_reg(lcd0_PORT, (1 << DB4) | (1 << DB5) | (1 << DB6) | (1 << DB7));
}
static inline void lcd0_data_clear(void)
{
	lcd_clear_reg(lcd0_PORT, (1 << DB4) | (1 << DB5) | (1 << DB6) | (1 << DB7));
}

static FILE lcd0_stdout;

static int lcd0_putchar(char c, FILE *stream);

/*** Internal State ***/
static LCD0_Handler lcd0_setup = {
	// V-table
	.write = LCD0_write,
	.read = LCD0_read,
	.BF = LCD0_BF,
	.putch = LCD0_putch,
	.getch = LCD0_getch,
	.string = LCD0_string, // RAW
	.string_size = LCD0_string_size, // RAW
	.hspace = LCD0_hspace,
	.clear = LCD0_clear,
	.gotoxy = LCD0_gotoxy,
	.reboot = LCD0_reboot,
	.printf = printf
};

/*** Handler ***/
void lcd0_enable(volatile uint8_t *ddr, volatile uint8_t *pin, volatile uint8_t *port)
{
	// import parameters
	lcd0_DDR = ddr;
	lcd0_PIN = pin;
	lcd0_PORT = port;
	// LCD INIC
	LCD0_inic();
	
	lcd0_stdout = (FILE) FDEV_SETUP_STREAM(lcd0_putchar, NULL, _FDEV_SETUP_WRITE);
	stdout = &lcd0_stdout;  // Redirect printf to the LCD
}

LCD0_Handler* lcd0(void){ return &lcd0_setup; }

/*** Procedure & Function definition ***/
void LCD0_inic(void)
{
	// initialize variables
	*lcd0_DDR = ((1 << RS) | (1 << RW) | (1 << EN));
	*lcd0_PORT = 0xFF;
	lcd0_detect = *lcd0_PIN & (1 << NC);
	// INICIALIZACAO LCD data sheet
	_delay_ms(40); // using clock at 16Mhz
	LCD0_write(0x30, INST); // 0x30 8 bit, 1 line, 5x8, --, --
	_delay_ms(5);
	LCD0_write(0x30, INST); // 0x30 8 bit, 1 line, 5x8, --, --
	_delay_us(150);
	LCD0_write(0x30, INST); // 0x30 8 bit, 1 line, 5x8, --, --
	_delay_us(150);
	LCD0_write(0x20, INST); // 0x20 4 bit, 1 line, 5x8, --, --
	_delay_us(150);
	LCD0_write(0x28, INST); // 0x28 4 bit, 2 line, 5x8, --, --
	_delay_us(50);
	LCD0_write(0x0C, INST); // 0x0C Display ON, Cursor OFF, Blink ON
	_delay_us(50);
	LCD0_write(0x01, INST); // 0x01 Display clear
	_delay_ms(2);
	LCD0_write(0x06, INST); // 0x04 Cursor dir, Display shift
	_delay_us(50);
	LCD0_gotoxy(0,0);
	LCD0_BF();
}
void LCD0_write(char c, unsigned short D_I)
{
	// Always write: RW=0
	lcd0_rw_clear();
	lcd0_data_ddr_set();
	
	// Select instruction/data
	if(D_I) lcd0_rs_set();  
	else    lcd0_rs_clear();
	
	lcd0_en_set();
	// --- High nibble ---
	if(c & 0x80) *lcd0_PORT |= 1 << DB7; else *lcd0_PORT &= ~(1 << DB7);
	if(c & 0x40) *lcd0_PORT |= 1 << DB6; else *lcd0_PORT &= ~(1 << DB6);
	if(c & 0x20) *lcd0_PORT |= 1 << DB5; else *lcd0_PORT &= ~(1 << DB5);
	if(c & 0x10) *lcd0_PORT |= 1 << DB4; else *lcd0_PORT &= ~(1 << DB4);
	lcd0_en_clear();
	
	lcd0_en_set();
	// --- Low nibble ---
	if(c & 0x08) *lcd0_PORT |= 1 << DB7; else *lcd0_PORT &= ~(1 << DB7);
	if(c & 0x04) *lcd0_PORT |= 1 << DB6; else *lcd0_PORT &= ~(1 << DB6);
	if(c & 0x02) *lcd0_PORT |= 1 << DB5; else *lcd0_PORT &= ~(1 << DB5);
	if(c & 0x01) *lcd0_PORT |= 1 << DB4; else *lcd0_PORT &= ~(1 << DB4);
	lcd0_en_clear();
	
	// Return data bus to input
	lcd0_data_ddr_clear();
	lcd0_data_set();
	
    // Command execution time (normal instructions: ~37 µs)
    _delay_us(40);
}
char LCD0_read(unsigned short D_I)
{
	char data = 0x00; char c = 0x00;
	
	// Configure bus for input
	lcd0_data_ddr_clear();
	lcd0_data_set();
	
	// RW=1 (read)
	lcd0_rw_set();
	
	// RS = data/instruction
	if(D_I) lcd0_rs_set();  
	else    lcd0_rs_clear();
	
	lcd0_en_set();
	// --- High nibble ---
	//_delay_us(1);   // let data settle
	data = *lcd0_PIN;
	lcd0_en_clear();
	
	if(data & (1 << DB7)) c |= 1 << 7; else c &= ~(1 << 7);
	if(data & (1 << DB6)) c |= 1 << 6; else c &= ~(1 << 6);
	if(data & (1 << DB5)) c |= 1 << 5; else c &= ~(1 << 5);
	if(data & (1 << DB4)) c |= 1 << 4; else c &= ~(1 << 4);
	
	lcd0_en_set();
	// --- Low nibble ---
	//_delay_us(1);
	data = *lcd0_PIN;
	lcd0_en_clear();
	 
	if(data & (1 << DB7)) c |= 1 << 3; else c &= ~(1 << 3);
	if(data & (1 << DB6)) c |= 1 << 2; else c &= ~(1 << 2);
	if(data & (1 << DB5)) c |= 1 << 1; else c &= ~(1 << 1);
	if(data & (1 << DB4)) c |= 1 << 0; else c &= ~(1 << 0);	
	
	return c;
}
uint8_t LCD0_BF(void)
{
	uint8_t i;
	char inst = 0x80;
	for(i=0; 0x80 & inst; i++){
		inst = LCD0_read(INST);
		if(i > 50)
			break;
	}
	return (inst & 0x7F);
}
uint8_t LCD0_putch(char c)
{
	LCD0_write(c, DATA);
	return LCD0_BF();
}
char LCD0_getch(void)
{
	return LCD0_read(DATA);
}
void LCD0_string(const char* s)
{
	while(*s){
		LCD0_putch(*(s++));
	}
}
void LCD0_string_size(const char* s, uint8_t size)
{
	uint8_t pos = 0;
	while(*s){
		pos++;
		if(pos > size) // 1 TO SIZE+1
			break;
		LCD0_putch(*(s++));
	}
	while(pos < size){ // TO SIZE
		LCD0_putch(' ');
		pos++;
	}
}
void LCD0_hspace(uint8_t n)
{
	for(; n; n--){
		LCD0_putch(' ');
	}
}
void LCD0_clear(void)
{
	LCD0_write(0x01, INST);
    _delay_ms(1.53);
}
void LCD0_gotoxy(unsigned int y, unsigned int x)
{
	uint8_t addr = row_offset[y] + x;
	LCD0_write(0x80 | addr, INST);
}
void LCD0_reboot(void)
{
	// low high detect pin NC
	uint8_t tmp = *lcd0_PIN & (1 << NC);
	uint8_t i = tmp ^ lcd0_detect;
	i &= tmp;
	if(i)
		LCD0_inic();
	lcd0_detect = tmp;
}
// Custom character output function
int lcd0_putchar(char c, FILE *stream) {
	(void) stream;
	
	uint8_t pos = LCD0_putch(c);
	
	if (pos == row_offset[0]) {
		LCD0_gotoxy(0, 0);
	}
	else if (pos == row_offset[2]) {
		LCD0_gotoxy(1, 0);
	}
	else if (pos == row_offset[3]) {
		LCD0_gotoxy(2, 0);
	}
	else if (pos == row_offset[1]) {
		LCD0_gotoxy(3, 0);
	}
	return 0;
}

/*** EOF ***/

