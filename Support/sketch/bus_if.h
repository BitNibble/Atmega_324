#ifndef _BUS_IF_H_
#define _BUS_IF_H_

#include <stdint.h>

/* 1. Universal SPI Bus (works on AVR & STM32) */
typedef struct {
    void    (*cs_low)(void);
    void    (*cs_high)(void);
    uint8_t (*transfer)(uint8_t tx);
    void    (*transfer_buf)(const uint8_t* tx, uint8_t* rx, uint16_t len);
} bus_spi_t;

/* 2. Universal I2C / TWI Bus */
typedef struct {
    uint8_t (*write)(uint8_t dev_addr, const uint8_t* data, uint16_t len);
    uint8_t (*read)(uint8_t dev_addr, uint8_t* data, uint16_t len);
    uint8_t (*mem_write)(uint8_t dev_addr, uint8_t reg, const uint8_t* data, uint16_t len);
    uint8_t (*mem_read)(uint8_t dev_addr, uint8_t reg, uint8_t* data, uint16_t len);
} bus_i2c_t;

/* 3. Universal UART Stream */
typedef struct {
    void     (*write)(const uint8_t* data, uint16_t len);
    uint16_t (*available)(void);
    uint16_t (*read)(uint8_t* data, uint16_t max_len);
} bus_uart_t;

#endif

