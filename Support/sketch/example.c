#include "atmega324a.h"

#define REG_MAP_BASE  ((volatile uint8_t*)0x0000)
#define REG_MAP_SIZE  256U

/* Skip destructive-read addresses (e.g., SPDR=0x4E, UDR0=0xC6, UDR1=0xCE on ATmega324A) */
static inline uint8_t is_unsafe_reg(uint16_t addr)
{
    return (addr == 0x004E) || (addr == 0x00C6) || (addr == 0x00CE);
}

void reg_snapshot(uint8_t out_buf[REG_MAP_SIZE])
{
    for (uint16_t addr = 0; addr < REG_MAP_SIZE; addr++) {
        out_buf[addr] = is_unsafe_reg(addr) ? 0x00U : REG_MAP_BASE[addr];
    }
}

/******************************************************************/
/* Render only changed bits of the 256-byte register map on ST7789 */
void st7789_render_reg_matrix(const uint8_t curr[256], uint8_t prev[256])
{
    for (uint16_t addr = 0; addr < 256U; addr++) {
        uint8_t diff = curr[addr] ^ prev[addr];
        if (!diff) continue;

        uint8_t row = (uint8_t)(addr >> 4);   /* 0..15 */
        uint8_t col = (uint8_t)(addr & 0x0F); /* 0..15 */

        for (uint8_t bit = 0; bit < 8U; bit++) {
            if (diff & (1U << (7U - bit))) {
                uint16_t x = 36U + (col * 12U) + bit; /* MSB on left */
                uint16_t y = 8U + (row * 14U);
                uint16_t color = (curr[addr] & (1U << (7U - bit))) ? 0xFD20U : 0x1082U; /* Amber vs Dim Slate */
                st7789_fill_rect(x, y, 1U, 10U, color);
            }
        }
        prev[addr] = curr[addr];
    }
}
