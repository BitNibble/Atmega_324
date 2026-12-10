/**********************************************************************
    W25Qxx (W25Q32 / W25Q64 / W25Q128 SPI NOR Flash Memory)
Author:   <sergio.salazar.santos@gmail.com>
License:  GNU General Public License
Hardware: Atmega324A (SPI Mode 0)
Date:     10/12/2026
**********************************************************************/
/*** Library ***/
#include "w25qxx.h"

/*** Procedure & Function Declaration ***/
static uint32_t W25Q_read_jedec_id(w25qxx_par* par);
static void W25Q_read_unique_id(w25qxx_par* par);
static uint8_t W25Q_is_busy(w25qxx_par* par);
static void W25Q_wait_ready(w25qxx_par* par);
static void W25Q_read_buffer(w25qxx_par* par, uint32_t addr, uint8_t* dst, uint16_t len);
static void W25Q_write_page(w25qxx_par* par, uint32_t addr, const uint8_t* src, uint16_t len);
static void W25Q_write_buffer(w25qxx_par* par, uint32_t addr, const uint8_t* src, uint16_t len);
static void W25Q_erase_sector(w25qxx_par* par, uint32_t sector_addr);
static void W25Q_erase_block64(w25qxx_par* par, uint32_t block_addr);
static void W25Q_erase_chip(w25qxx_par* par);
static void W25Q_power_down(w25qxx_par* par);
static void W25Q_wake_up(w25qxx_par* par);

/*** Shared V-Table ***/
static w25qxx_run run_setup = {
    .read_jedec_id = W25Q_read_jedec_id,
    .read_unique_id = W25Q_read_unique_id,
    .is_busy       = W25Q_is_busy,
    .wait_ready    = W25Q_wait_ready,
    .read_buffer   = W25Q_read_buffer,
    .write_page    = W25Q_write_page,
    .write_buffer  = W25Q_write_buffer,
    .erase_sector  = W25Q_erase_sector,
    .erase_block64 = W25Q_erase_block64,
    .erase_chip    = W25Q_erase_chip,
    .power_down    = W25Q_power_down,
    .wake_up       = W25Q_wake_up
};

/*** Internal SPI Chip-Select & 24-Bit Address Helpers ***/
static inline void W25Q_cs_low(w25qxx_par* par)
{
    par->spi->mode(SPI_MODE0);
    par->cs_gpio->port.var &= ~par->cs_mask;
}

static inline void W25Q_cs_high(w25qxx_par* par)
{
    par->cs_gpio->port.var |= par->cs_mask;
}

static void W25Q_send_addr24(w25qxx_par* par, uint32_t addr)
{
    par->spi->write((uint8_t)((addr >> 16) & 0xFFU));
    par->spi->write((uint8_t)((addr >> 8)  & 0xFFU));
    par->spi->write((uint8_t)(addr & 0xFFU));
}

static void W25Q_write_enable(w25qxx_par* par)
{
    W25Q_cs_low(par);
    par->spi->write(W25Q_CMD_WRITE_ENABLE);
    W25Q_cs_high(par);
}

/*** Constructor ***/
W25QXX_Handle w25qxx_enable(Atmega324A_GpioRegister* cs_gpio, uint8_t cs_bit)
{
    uint8_t mask = (uint8_t)(1U << (cs_bit & 0x07));

    cs_gpio->ddr.var  |= mask;
    cs_gpio->port.var |= mask; // CS idle HIGH

    W25QXX_Handle setup = {
        .par = {
            .spi             = spi(),
            .cs_gpio         = cs_gpio,
            .cs_mask         = mask,
            .manufacturer_id = 0U,
            .memory_type     = 0U,
            .capacity_id     = 0U,
            .capacity_bytes  = 0UL,
            .total_sectors   = 0UL,
            .unique_id       = {0}
        },
        .run = &run_setup
    };

    W25Q_wake_up(&setup.par);
    (void)W25Q_read_jedec_id(&setup.par);
    W25Q_read_unique_id(&setup.par);

    return setup;
}

/*** Procedure & Function Definition ***/
static uint32_t W25Q_read_jedec_id(w25qxx_par* par)
{
    W25Q_cs_low(par);
    par->spi->write(W25Q_CMD_JEDEC_ID);
    par->manufacturer_id = par->spi->read();
    par->memory_type     = par->spi->read();
    par->capacity_id     = par->spi->read();
    W25Q_cs_high(par);

    if(par->capacity_id >= 0x11U && par->capacity_id <= 0x19U){
        par->capacity_bytes = (1UL << par->capacity_id); // 0x16->4MB, 0x17->8MB, 0x18->16MB
        par->total_sectors  = par->capacity_bytes / W25Q_SECTOR_SIZE;
    }

    return ((uint32_t)par->manufacturer_id << 16) |
           ((uint32_t)par->memory_type     << 8)  |
           (uint32_t)par->capacity_id;
}

static void W25Q_read_unique_id(w25qxx_par* par)
{
    W25Q_cs_low(par);
    par->spi->write(W25Q_CMD_UNIQUE_ID);
    // 4 dummy bytes required before 64-bit Unique ID
    for(uint8_t d = 0U; d < 4U; d++) (void)par->spi->read();
    for(uint8_t i = 0U; i < 8U; i++) par->unique_id[i] = par->spi->read();
    W25Q_cs_high(par);
}

static uint8_t W25Q_is_busy(w25qxx_par* par)
{
    W25Q_cs_low(par);
    par->spi->write(W25Q_CMD_READ_SR1);
    uint8_t sr1 = par->spi->read();
    W25Q_cs_high(par);

    return (sr1 & W25Q_SR1_BUSY) ? 1U : 0U;
}

static void W25Q_wait_ready(w25qxx_par* par)
{
    while(W25Q_is_busy(par)){
        _delay_us(50);
    }
}

static void W25Q_read_buffer(w25qxx_par* par, uint32_t addr, uint8_t* dst, uint16_t len)
{
    if(!dst || len == 0U) return;

    W25Q_wait_ready(par);

    W25Q_cs_low(par);
    par->spi->write(W25Q_CMD_READ_DATA);
    W25Q_send_addr24(par, addr);
    par->spi->transfer_buffer(NULL, dst, len);
    W25Q_cs_high(par);
}

static void W25Q_write_page(w25qxx_par* par, uint32_t addr, const uint8_t* src, uint16_t len)
{
    if(!src || len == 0U) return;
    if(len > W25Q_PAGE_SIZE) len = W25Q_PAGE_SIZE;

    W25Q_wait_ready(par);
    W25Q_write_enable(par);

    W25Q_cs_low(par);
    par->spi->write(W25Q_CMD_PAGE_PROGRAM);
    W25Q_send_addr24(par, addr);
    par->spi->transfer_buffer(src, NULL, len);
    W25Q_cs_high(par);

    W25Q_wait_ready(par);
}

static void W25Q_write_buffer(w25qxx_par* par, uint32_t addr, const uint8_t* src, uint16_t len)
{
    if(!src || len == 0U) return;

    uint16_t offset = 0U;
    while(offset < len){
        uint16_t page_rem = (uint16_t)(W25Q_PAGE_SIZE - (addr & 0xFFUL));
        uint16_t chunk    = (uint16_t)(len - offset);
        if(chunk > page_rem) chunk = page_rem;

        W25Q_write_page(par, addr, &src[offset], chunk);

        addr   += chunk;
        offset += chunk;
    }
}

static void W25Q_erase_sector(w25qxx_par* par, uint32_t sector_addr)
{
    W25Q_wait_ready(par);
    W25Q_write_enable(par);

    W25Q_cs_low(par);
    par->spi->write(W25Q_CMD_SECTOR_ERASE);
    W25Q_send_addr24(par, sector_addr & ~(W25Q_SECTOR_SIZE - 1UL));
    W25Q_cs_high(par);

    W25Q_wait_ready(par); // Typical ~45 ms, max 400 ms
}

static void W25Q_erase_block64(w25qxx_par* par, uint32_t block_addr)
{
    W25Q_wait_ready(par);
    W25Q_write_enable(par);

    W25Q_cs_low(par);
    par->spi->write(W25Q_CMD_BLOCK64_ERASE);
    W25Q_send_addr24(par, block_addr & ~(W25Q_BLOCK64_SIZE - 1UL));
    W25Q_cs_high(par);

    W25Q_wait_ready(par);
}

static void W25Q_erase_chip(w25qxx_par* par)
{
    W25Q_wait_ready(par);
    W25Q_write_enable(par);

    W25Q_cs_low(par);
    par->spi->write(W25Q_CMD_CHIP_ERASE);
    W25Q_cs_high(par);

    W25Q_wait_ready(par); // Takes ~10-40 seconds on W25Q128
}

static void W25Q_power_down(w25qxx_par* par)
{
    W25Q_wait_ready(par);
    W25Q_cs_low(par);
    par->spi->write(W25Q_CMD_POWER_DOWN);
    W25Q_cs_high(par);
    _delay_us(5);
}

static void W25Q_wake_up(w25qxx_par* par)
{
    W25Q_cs_low(par);
    par->spi->write(W25Q_CMD_RELEASE_PD);
    W25Q_cs_high(par);
    _delay_us(5);
}

/*** EOF ***/

