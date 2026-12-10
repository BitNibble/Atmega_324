/**********************************************************************
    LCD2004_I2C (HD44780 20x4 / 16x2 via PCF8574 I2C Backpack)
Author:   <sergio.salazar.santos@gmail.com>
License:  GNU General Public License
Hardware: Atmega324A + PCF8574 Backpack (0x27 / 0x3F)
Date:     10/12/2026
**********************************************************************/
#ifndef _LCD2004_I2C_H_
	#define _LCD2004_I2C_H_

/*** Library ***/
#include "atmega324a.h"
#include "pcf8574.h"

/*** Constant & Macro ***/
#define LCD_I2C_ADDR_DEFAULT 0x27 // Common PCF8574T backpack address (0x3F for PCF8574AT)

// Standard PCF8574 Backpack Bit Mapping
#define LCD_BP_RS  (1U << 0) // P0: Register Select (0 = Command, 1 = Data)
#define LCD_BP_RW  (1U << 1) // P1: Read/Write (0 = Write, 1 = Read)
#define LCD_BP_EN  (1U << 2) // P2: Enable Strobe
#define LCD_BP_BL  (1U << 3) // P3: Backlight Control (1 = ON, 0 = OFF)

// HD44780 Commands
#define LCD_CMD_CLEAR      0x01
#define LCD_CMD_HOME       0x02
#define LCD_CMD_ENTRY_INC  0x06
#define LCD_CMD_DISP_OFF   0x08
#define LCD_CMD_DISP_ON    0x0C
#define LCD_CMD_CURSOR_ON  0x0E
#define LCD_CMD_BLINK_ON   0x0F
#define LCD_CMD_4BIT_2LINE 0x28
#define LCD_CMD_CGRAM_ADDR 0x40
#define LCD_CMD_DDRAM_ADDR 0x80

/*** Parameter (Per-Instance State) ***/
typedef struct {
    PCF8574_Handle io;
    uint8_t rows;      // 4 (LCD2004) or 2 (LCD1602)
    uint8_t cols;      // 20 or 16
    uint8_t cur_row;   // Tracked cursor row for clean 4-row auto-wrap
    uint8_t cur_col;   // Tracked cursor column
    uint8_t bl_mask;   // LCD_BP_BL when ON, 0x00 when OFF
    uint8_t disp_ctrl; // Shadow Display/Cursor/Blink control byte
} lcd2004_i2c_par;

/*** V-Table (Shared in Flash) ***/
typedef const struct {
    void (*command)(lcd2004_i2c_par* par, uint8_t cmd);
    void (*clear)(lcd2004_i2c_par* par);
    void (*home)(lcd2004_i2c_par* par);
    void (*gotoxy)(lcd2004_i2c_par* par, uint8_t row, uint8_t col);
    void (*putch)(lcd2004_i2c_par* par, char c);
    void (*puts)(lcd2004_i2c_par* par, const char* s);
    void (*puts_at)(lcd2004_i2c_par* par, uint8_t row, uint8_t col, const char* s);
    void (*string_size)(lcd2004_i2c_par* par, const char* s, uint8_t size);
    void (*put_int)(lcd2004_i2c_par* par, int32_t num);
    void (*put_float)(lcd2004_i2c_par* par, float num, uint8_t decimals);
    void (*backlight)(lcd2004_i2c_par* par, uint8_t on);
    void (*display)(lcd2004_i2c_par* par, uint8_t on);
    void (*cursor)(lcd2004_i2c_par* par, uint8_t on);
    void (*blink)(lcd2004_i2c_par* par, uint8_t on);
    void (*create_char)(lcd2004_i2c_par* par, uint8_t slot, const uint8_t charmap[8]);
} lcd2004_i2c_run;

/*** Multi-Instance Handle ***/
typedef struct {
    lcd2004_i2c_par par;
    lcd2004_i2c_run* run;
} LCD2004_I2C_Handle;

LCD2004_I2C_Handle lcd2004_i2c_enable(uint8_t i2c_addr, uint8_t twi_prescaler, uint8_t rows, uint8_t cols);

#endif
/*** EOF ***/

