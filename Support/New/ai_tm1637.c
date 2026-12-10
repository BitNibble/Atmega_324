/**********************************************************************
    TM1637 (2-Wire 4-Digit / 6-Digit 7-Segment Display & Key Scanner)
Author:   <sergio.salazar.santos@gmail.com>
License:  GNU General Public License
Hardware: Atmega324A
Date:     10/12/2026
**********************************************************************/
/*** Library ***/
#include "tm1637.h"

/*** 7-Segment Hex Font (0..9, A..F) in Flash ***/
static const uint8_t TM1637_HEX_FONT[16] = {
    0x3FU, // 0
    0x06U, // 1
    0x5BU, // 2
    0x4FU, // 3
    0x66U, // 4
    0x6DU, // 5
    0x7DU, // 6
    0x07U, // 7
    0x7FU, // 8
    0x6FU, // 9
    0x77U, // A
    0x7CU, // b
    0x39U, // C
    0x5EU, // d
    0x79U, // E
    0x71U  // F
};

/*** Procedure & Function Declaration ***/
static void TM1637_set_brightness(tm1637_par* par, uint8_t level, uint8_t on);
static void TM1637_clear(tm1637_par* par);
static void TM1637_flush(tm1637_par* par);
static void TM1637_set_segments(tm1637_par* par, const uint8_t* segs, uint8_t len, uint8_t pos);
static void TM1637_set_digit(tm1637_par* par, uint8_t pos, uint8_t val, uint8_t dp);
static void TM1637_print_int(tm1637_par* par, int32_t num);
static void TM1637_print_float(tm1637_par* par, float num, uint8_t decimals);
static void TM1637_print_clock(tm1637_par* par, uint8_t hours, uint8_t minutes, uint8_t colon_on);
static void TM1637_print_str(tm1637_par* par, const char* s);
static uint8_t TM1637_read_keys(tm1637_par* par);

/*** Shared V-Table ***/
static tm1637_run run_setup = {
    .set_brightness = TM1637_set_brightness,
    .clear          = TM1637_clear,
    .flush          = TM1637_flush,
    .set_segments   = TM1637_set_segments,
    .set_digit      = TM1637_set_digit,
    .print_int      = TM1637_print_int,
    .print_float    = TM1637_print_float,
    .print_clock    = TM1637_print_clock,
    .print_str      = TM1637_print_str,
    .read_keys      = TM1637_read_keys
};

/*** Internal Open-Drain 2-Wire Protocol Helpers ***/
static inline void TM1637_clk_low(tm1637_par* par)
{
    par->gpio->ddr.var  |=  par->clk_mask;
    par->gpio->port.var &= ~par->clk_mask;
}

static inline void TM1637_clk_high(tm1637_par* par)
{
    par->gpio->ddr.var  &= ~par->clk_mask;
    par->gpio->port.var |=  par->clk_mask;
}

static inline void TM1637_dio_low(tm1637_par* par)
{
    par->gpio->ddr.var  |=  par->dio_mask;
    par->gpio->port.var &= ~par->dio_mask;
}

static inline void TM1637_dio_high(tm1637_par* par)
{
    par->gpio->ddr.var  &= ~par->dio_mask;
    par->gpio->port.var |=  par->dio_mask;
}

static void TM1637_start(tm1637_par* par)
{
    TM1637_dio_high(par);
    TM1637_clk_high(par);
    _delay_us(5);
    TM1637_dio_low(par);
    _delay_us(5);
}

static void TM1637_stop(tm1637_par* par)
{
    TM1637_clk_low(par);
    _delay_us(5);
    TM1637_dio_low(par);
    _delay_us(5);
    TM1637_clk_high(par);
    _delay_us(5);
    TM1637_dio_high(par);
    _delay_us(5);
}

static uint8_t TM1637_write_byte(tm1637_par* par, uint8_t data)
{
    // Shift 8 bits LSB-first
    for(uint8_t i = 0U; i < 8U; i++){
        TM1637_clk_low(par);
        _delay_us(3);
        if(data & (uint8_t)(1U << i)) TM1637_dio_high(par);
        else                          TM1637_dio_low(par);
        _delay_us(3);
        TM1637_clk_high(par);
        _delay_us(5);
    }

    // 9th clock cycle: release DIO and sample ACK
    TM1637_clk_low(par);
    TM1637_dio_high(par);
    _delay_us(5);
    TM1637_clk_high(par);
    _delay_us(5);
    uint8_t ack = (par->gpio->pin.var & par->dio_mask) ? 0U : 1U;
    TM1637_clk_low(par);
    _delay_us(3);

    return ack;
}

/*** Constructor ***/
TM1637_Handle tm1637_enable(
    Atmega324A_GpioRegister* gpio,
    uint8_t clk_bit,
    uint8_t dio_bit,
    uint8_t num_digits,
    uint8_t brightness
)
{
    uint8_t c_m = (uint8_t)(1U << (clk_bit & 0x07));
    uint8_t d_m = (uint8_t)(1U << (dio_bit & 0x07));
    uint8_t digs = (num_digits == 6U) ? 6U : 4U;

    TM1637_Handle setup = {
        .par = {
            .gpio       = gpio,
            .clk_mask   = c_m,
            .dio_mask   = d_m,
            .num_digits = digs,
            .brightness = (brightness & 0x07U),
            .display_on = 1U,
            .segments   = {0}
        },
        .run = &run_setup
    };

    TM1637_clk_high(&setup.par);
    TM1637_dio_high(&setup.par);
    TM1637_clear(&setup.par);
    TM1637_set_brightness(&setup.par, brightness, 1U);

    return setup;
}

/*** Procedure & Function Definition ***/
static void TM1637_set_brightness(tm1637_par* par, uint8_t level, uint8_t on)
{
    par->brightness = (level & 0x07U);
    par->display_on = on ? 1U : 0U;

    uint8_t ctrl = par->display_on ? (uint8_t)(TM1637_CMD_DISP_ON | par->brightness) : TM1637_CMD_DISP_OFF;
    TM1637_start(par);
    (void)TM1637_write_byte(par, ctrl);
    TM1637_stop(par);
}

static void TM1637_flush(tm1637_par* par)
{
    // Command 1: Set Auto-Increment Data Mode
    TM1637_start(par);
    (void)TM1637_write_byte(par, TM1637_CMD_DATA_AUTO);
    TM1637_stop(par);

    // Command 2: Write segment bytes starting at Grid 0 (0xC0)
    TM1637_start(par);
    (void)TM1637_write_byte(par, TM1637_CMD_ADDR_BASE);
    for(uint8_t i = 0U; i < par->num_digits; i++){
        (void)TM1637_write_byte(par, par->segments[i]);
    }
    TM1637_stop(par);

    // Command 3: Refresh Display Control / Brightness
    uint8_t ctrl = par->display_on ? (uint8_t)(TM1637_CMD_DISP_ON | par->brightness) : TM1637_CMD_DISP_OFF;
    TM1637_start(par);
    (void)TM1637_write_byte(par, ctrl);
    TM1637_stop(par);
}

static void TM1637_clear(tm1637_par* par)
{
    for(uint8_t i = 0U; i < par->num_digits; i++){
        par->segments[i] = TM1637_SEG_BLANK;
    }
    TM1637_flush(par);
}

static void TM1637_set_segments(tm1637_par* par, const uint8_t* segs, uint8_t len, uint8_t pos)
{
    if(!segs || pos >= par->num_digits) return;
    for(uint8_t i = 0U; i < len && (pos + i) < par->num_digits; i++){
        par->segments[pos + i] = segs[i];
    }
    TM1637_flush(par);
}

static void TM1637_set_digit(tm1637_par* par, uint8_t pos, uint8_t val, uint8_t dp)
{
    if(pos >= par->num_digits) return;
    uint8_t seg = (val < 16U) ? TM1637_HEX_FONT[val] : TM1637_SEG_BLANK;
    if(dp) seg |= TM1637_DP_FLAG;
    par->segments[pos] = seg;
    TM1637_flush(par);
}

static void TM1637_print_int(tm1637_par* par, int32_t num)
{
    uint8_t neg = 0U;
    uint32_t val;

    if(num < 0L){
        neg = 1U;
        val = (uint32_t)(-(num + 1L)) + 1UL;
    } else {
        val = (uint32_t)num;
    }

    for(int8_t i = (int8_t)(par->num_digits - 1U); i >= 0; i--){
        if(i == (int8_t)(par->num_digits - 1U)){
            par->segments[i] = TM1637_HEX_FONT[val % 10UL];
            val /= 10UL;
        } else if(val > 0UL){
            par->segments[i] = TM1637_HEX_FONT[val % 10UL];
            val /= 10UL;
        } else if(neg){
            par->segments[i] = TM1637_SEG_MINUS;
            neg = 0U;
        } else {
            par->segments[i] = TM1637_SEG_BLANK;
        }
    }
    TM1637_flush(par);
}

static void TM1637_print_float(tm1637_par* par, float num, uint8_t decimals)
{
    if(decimals >= par->num_digits) decimals = (uint8_t)(par->num_digits - 1U);

    int32_t scale = 1L;
    for(uint8_t d = 0U; d < decimals; d++) scale *= 10L;

    int32_t scaled = (num >= 0.0f) ? (int32_t)((num * (float)scale) + 0.5f)
                                   : (int32_t)((num * (float)scale) - 0.5f);

    uint8_t neg = (scaled < 0L) ? 1U : 0U;
    uint32_t val = neg ? ((uint32_t)(-(scaled + 1L)) + 1UL) : (uint32_t)scaled;
    uint8_t dp_pos = (uint8_t)(par->num_digits - 1U - decimals);

    for(int8_t i = (int8_t)(par->num_digits - 1U); i >= 0; i--){
        uint8_t idx = (uint8_t)i;
        if(idx >= dp_pos || val > 0UL){
            par->segments[idx] = TM1637_HEX_FONT[val % 10UL];
            val /= 10UL;
        } else if(neg){
            par->segments[idx] = TM1637_SEG_MINUS;
            neg = 0U;
        } else {
            par->segments[idx] = TM1637_SEG_BLANK;
        }
        if(idx == dp_pos && decimals > 0U){
            par->segments[idx] |= TM1637_DP_FLAG;
        }
    }
    TM1637_flush(par);
}

static void TM1637_print_clock(tm1637_par* par, uint8_t hours, uint8_t minutes, uint8_t colon_on)
{
    par->segments[0] = TM1637_HEX_FONT[(hours / 10U) % 10U];
    par->segments[1] = (uint8_t)(TM1637_HEX_FONT[hours % 10U] | (colon_on ? TM1637_DP_FLAG : 0x00U));
    par->segments[2] = TM1637_HEX_FONT[(minutes / 10U) % 10U];
    par->segments[3] = TM1637_HEX_FONT[minutes % 10U];
    TM1637_flush(par);
}

static uint8_t TM1637_encode_char(char c)
{
    if(c >= '0' && c <= '9') return TM1637_HEX_FONT[(uint8_t)(c - '0')];
    if(c >= 'A' && c <= 'F') return TM1637_HEX_FONT[(uint8_t)(c - 'A' + 10)];
    if(c >= 'a' && c <= 'f') return TM1637_HEX_FONT[(uint8_t)(c - 'a' + 10)];
    switch(c){
        case '-': return TM1637_SEG_MINUS;
        case '*': return TM1637_SEG_DEGREE;
        case 'H': case 'h': return 0x76U;
        case 'L': case 'l': return 0x38U;
        case 'P': case 'p': return 0x73U;
        case 'U': case 'u': return 0x3EU;
        case 'n': return 0x54U;
        case 'r': return 0x50U;
        default:  return TM1637_SEG_BLANK;
    }
}

static void TM1637_print_str(tm1637_par* par, const char* s)
{
    uint8_t idx = 0U;
    while(s && *s && idx < par->num_digits){
        uint8_t seg = TM1637_encode_char(*s++);
        if(*s == '.'){
            seg |= TM1637_DP_FLAG;
            s++;
        }
        par->segments[idx++] = seg;
    }
    while(idx < par->num_digits){
        par->segments[idx++] = TM1637_SEG_BLANK;
    }
    TM1637_flush(par);
}

static uint8_t TM1637_read_keys(tm1637_par* par)
{
    uint8_t keys = 0U;

    TM1637_start(par);
    (void)TM1637_write_byte(par, TM1637_CMD_READ_KEYS);
    TM1637_dio_high(par);

    for(uint8_t i = 0U; i < 8U; i++){
        TM1637_clk_low(par);
        _delay_us(5);
        TM1637_clk_high(par);
_delay_us(5);
if(par->gpio->pin.var & par->dio_mask){
keys |= (uint8_t)(1U << i);
}
}
// 9th clock ACK
TM1637_clk_low(par);
_delay_us(5);
TM1637_clk_high(par);
_delay_us(5);
TM1637_stop(par);
return keys;
}
/*** EOF ***/

