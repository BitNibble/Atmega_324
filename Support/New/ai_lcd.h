/**********************************************************************
    LCD (HD44780 4-Bit Parallel 16x2 / 20x4 Character Display)
Author:   <sergio.salazar.santos@gmail.com>
License:  GNU General Public License
Hardware: Atmega324A
Date:     10/12/2026
**********************************************************************/
#ifndef _LCD_H_
	#define _LCD_H_

/*** Library ***/
#include "atmega324a.h"

/*** Constant & Macro ***/
#define LCD_RW_UNUSED      0xFF

// HD44780 Commands
#define LCD_CMD_CLEAR      0x01
#define LCD_CMD_HOME       0x02
#define LCD_CMD_ENTRY_INC  0x06
#define LCD_CMD_DISP_OFF   0x08
#define LCD_CMD_DISP_ON    0x0C
#define LCD_CMD_CURSOR_ON  0x0E
#define LCD_CMD_BLINK_ON   0x0F
#define LCD_CMD_SHIFT_L    0x18
#define LCD_CMD_SHIFT_R    0x1C
#define LCD_CMD_4BIT_2LINE 0x28
#define LCD_CMD_CGRAM_ADDR 0x40
#define LCD_CMD_DDRAM_ADDR 0x80

/*** Parameters (Per-Instance State) ***/
typedef struct {
    Atmega324A_GpioRegister* gpio;
    uint8_t rs_mask;
    uint8_t rw_mask;   // 0 if RW is tied to GND
    uint8_t en_mask;
    uint8_t d4_mask;
    uint8_t d5_mask;
    uint8_t d6_mask;
    uint8_t d7_mask;
    uint8_t data_mask; // Combined (d4 | d5 | d6 | d7)

    uint8_t rows;      // 2 (LCD1602) or 4 (LCD2004)
    uint8_t cols;      // 16 or 20
    uint8_t disp_ctrl; // Shadow register for Display/Cursor/Blink bits
} lcd_par;

/*** V-Table (Shared in Flash) ***/
typedef const struct {
    void (*command)(lcd_par* par, uint8_t cmd);
    void (*clear)(lcd_par* par);
    void (*home)(lcd_par* par);
    void (*gotoxy)(lcd_par* par, uint8_t row, uint8_t col);
    void (*putch)(lcd_par* par, char c);
    void (*puts)(lcd_par* par, const char* s);
    void (*puts_at)(lcd_par* par, uint8_t row, uint8_t col, const char* s);
    void (*put_int)(lcd_par* par, int32_t num);
    void (*put_float)(lcd_par* par, float num, uint8_t decimals);
    void (*display)(lcd_par* par, uint8_t on);
    void (*cursor)(lcd_par* par, uint8_t on);
    void (*blink)(lcd_par* par, uint8_t on);
    void (*create_char)(lcd_par* par, uint8_t slot, const uint8_t charmap[8]);
} lcd_run;

/*** Multi-Instance Handle ***/
typedef struct {
    lcd_par par;
    lcd_run* run;
} LCD_Handle;

LCD_Handle lcd_enable(
    Atmega324A_GpioRegister* gpio,
    uint8_t rs_bit,
    uint8_t rw_bit,
    uint8_t en_bit,
    uint8_t d4_bit,
    uint8_t d5_bit,
    uint8_t d6_bit,
    uint8_t d7_bit,
    uint8_t rows,
    uint8_t cols
);

#endif
/*** EOF ***/

