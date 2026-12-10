/**********************************************************************
    W25Qxx (W25Q32 / W25Q64 / W25Q128 SPI NOR Flash Memory)
Author:   <sergio.salazar.santos@gmail.com>
License:  GNU General Public License
Hardware: Atmega324A (SPI Mode 0)
Date:     10/12/2026
**********************************************************************/
#ifndef _W25QXX_H_
	#define _W25QXX_H_

/*** Library ***/
#include "atmega324a.h"
#include "atmega324a_spi.h"

/*** Constant & Macro ***/
#define W25Q_PAGE_SIZE          256U
#define W25Q_SECTOR_SIZE        4096UL
#define W25Q_BLOCK32_SIZE       32768UL
#define W25Q_BLOCK64_SIZE       65536UL

// Winbond SPI Flash Commands
#define W25Q_CMD_WRITE_ENABLE   0x06
#define W25Q_CMD_WRITE_DISABLE  0x04
#define W25Q_CMD_READ_SR1       0x05
#define W25Q_CMD_READ_SR2       0x35
#define W25Q_CMD_WRITE_SR       0x01
#define W25Q_CMD_READ_DATA      0x03
#define W25Q_CMD_FAST_READ      0x0B
#define W25Q_CMD_PAGE_PROGRAM   0x02
#define W25Q_CMD_SECTOR_ERASE   0x20 // 4 KB Sector Erase
#define W25Q_CMD_BLOCK32_ERASE  0x52 // 32 KB Block Erase
#define W25Q_CMD_BLOCK64_ERASE  0xD8 // 64 KB Block Erase
#define W25Q_CMD_CHIP_ERASE     0xC7 // Full Chip Erase
#define W25Q_CMD_POWER_DOWN     0xB9
#define W25Q_CMD_RELEASE_PD     0xAB
#define W25Q_CMD_JEDEC_ID       0x9F
#define W25Q_CMD_UNIQUE_ID      0x4B

// Status Register 1 Flags
#define W25Q_SR1_BUSY           (1U << 0)
#define W25Q_SR1_WEL            (1U << 1)

/*** Parameters (Per-Instance State) ***/
typedef struct {
    SPI_Handler* spi;
    Atmega324A_GpioRegister* cs_gpio;
    uint8_t cs_mask;

    uint8_t manufacturer_id;  // 0xEF = Winbond
    uint8_t memory_type;      // 0x40 = SPI NOR
    uint8_t capacity_id;      // 0x16 = W25Q32, 0x17 = W25Q64, 0x18 = W25Q128
    uint32_t capacity_bytes;  // Auto-detected capacity (e.g. 16777216UL for W25Q128)
    uint32_t total_sectors;   // Total 4 KB sectors (4096 for W25Q128)
    uint8_t unique_id[8];     // 64-bit factory unique ID
} w25qxx_par;

/*** V-Table (Shared in Flash) ***/
typedef const struct {
    uint32_t (*read_jedec_id)(w25qxx_par* par);
    void (*read_unique_id)(w25qxx_par* par);
    uint8_t (*is_busy)(w25qxx_par* par);
    void (*wait_ready)(w25qxx_par* par);
    void (*read_buffer)(w25qxx_par* par, uint32_t addr, uint8_t* dst, uint16_t len);
    void (*write_page)(w25qxx_par* par, uint32_t addr, const uint8_t* src, uint16_t len);
    void (*write_buffer)(w25qxx_par* par, uint32_t addr, const uint8_t* src, uint16_t len);
    void (*erase_sector)(w25qxx_par* par, uint32_t sector_addr); // Erases 4 KB sector containing addr
    void (*erase_block64)(w25qxx_par* par, uint32_t block_addr); // Erases 64 KB block containing addr
    void (*erase_chip)(w25qxx_par* par);                         // Full chip erase (takes several seconds)
    void (*power_down)(w25qxx_par* par);
    void (*wake_up)(w25qxx_par* par);
} w25qxx_run;

/*** Multi-Instance Handle ***/
typedef struct {
    w25qxx_par par;
    w25qxx_run* run;
} W25QXX_Handle;

W25QXX_Handle w25qxx_enable(Atmega324A_GpioRegister* cs_gpio, uint8_t cs_bit);

#endif
/*** EOF ***/

