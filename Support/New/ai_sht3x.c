/**********************************************************************
    SHT3x (SHT30 / SHT31 / SHT35 High-Accuracy Temp & Humidity I2C Sensor)
Author:   <sergio.salazar.santos@gmail.com>
License:  GNU General Public License
Hardware: Atmega324A (TWI / I2C)
Date:     10/12/2026
**********************************************************************/
/*** Library ***/
#include "sht3x.h"

/*** Procedure & Function Declaration ***/
static void SHT3X_set_repeatability(sht3x_par* par, uint16_t single_cmd);
static uint8_t SHT3X_read(sht3x_par* par);
static void SHT3X_start_periodic(sht3x_par* par, uint16_t mps_cmd);
static uint8_t SHT3X_fetch_periodic(sht3x_par* par);
static void SHT3X_stop_periodic(sht3x_par* par);
static void SHT3X_heater(sht3x_par* par, uint8_t enable);
static uint16_t SHT3X_read_status(sht3x_par* par);
static void SHT3X_clear_status(sht3x_par* par);
static void SHT3X_soft_reset(sht3x_par* par);

/*** Shared V-Table ***/
static sht3x_run run_setup = {
    .set_repeatability = SHT3X_set_repeatability,
    .read              = SHT3X_read,
    .start_periodic    = SHT3X_start_periodic,
    .fetch_periodic    = SHT3X_fetch_periodic,
    .stop_periodic     = SHT3X_stop_periodic,
    .heater            = SHT3X_heater,
    .read_status       = SHT3X_read_status,
    .clear_status      = SHT3X_clear_status,
    .soft_reset        = SHT3X_soft_reset
};

/*** Sensirion CRC-8 (Polynomial 0x31, Init 0xFF) ***/
static uint8_t SHT3X_crc8(uint8_t msb, uint8_t lsb)
{
    uint8_t data[2] = {msb, lsb};
    uint8_t crc = 0xFFU;

    for(uint8_t i = 0U; i < 2U; i++){
        crc ^= data[i];
        for(uint8_t b = 0U; b < 8U; b++){
            if(crc & 0x80U) crc = (uint8_t)((crc << 1) ^ 0x31U);
            else            crc = (uint8_t)(crc << 1);
        }
    }
    return crc;
}

/*** Internal 16-Bit Command & 6-Byte Parser ***/
static void SHT3X_send_cmd16(sht3x_par* par, uint16_t cmd)
{
    par->twi->start();
    par->twi->connect(par->i2c_addr, TWI_WRITE);
    par->twi->master_write((uint8_t)(cmd >> 8));
    par->twi->master_write((uint8_t)(cmd & 0xFFU));
    par->twi->stop();
}

static uint8_t SHT3X_read_frame(sht3x_par* par)
{
    uint8_t buf[6];

    par->twi->start();
    par->twi->connect(par->i2c_addr, TWI_READ);
    for(uint8_t i = 0U; i < 5U; i++){
        buf[i] = par->twi->master_read(TWI_ACK);
    }
    buf[5] = par->twi->master_read(TWI_NACK);
    par->twi->stop();

    if(SHT3X_crc8(buf[0], buf[1]) != buf[2] || SHT3X_crc8(buf[3], buf[4]) != buf[5]){
        par->crc_ok = 0U;
        return 0U;
    }

    par->crc_ok   = 1U;
    par->raw_temp = ((uint16_t)buf[0] << 8) | buf[1];
    par->raw_rh   = ((uint16_t)buf[3] << 8) | buf[4];

    // Sensirion datasheet conversion equations
    par->temperature_c = -45.0f + (175.0f * ((float)par->raw_temp / 65535.0f));
    float rh           =  100.0f * ((float)par->raw_rh / 65535.0f);

    if(rh < 0.0f)   rh = 0.0f;
    if(rh > 100.0f) rh = 100.0f;
    par->humidity_rh = rh;

    return 1U;
}

/*** Constructor ***/
SHT3X_Handle sht3x_enable(uint8_t i2c_addr, uint16_t single_cmd)
{
    uint8_t addr = (i2c_addr == SHT3X_I2C_ADDR_HIGH) ? SHT3X_I2C_ADDR_HIGH : SHT3X_I2C_ADDR_LOW;
    uint16_t cmd = single_cmd ? single_cmd : SHT3X_CMD_SINGLE_HIGH;

    SHT3X_Handle setup = {
        .par = {
            .twi           = twi(),
            .i2c_addr      = addr,
            .single_cmd    = cmd,
            .status        = 0U,
            .raw_temp      = 0U,
            .raw_rh        = 0U,
            .temperature_c = 25.0f,
            .humidity_rh   = 50.0f,
            .crc_ok        = 0U
        },
        .run = &run_setup
    };

    SHT3X_soft_reset(&setup.par);
    SHT3X_clear_status(&setup.par);
    (void)SHT3X_read(&setup.par);

    return setup;
}

/*** Procedure & Function Definition ***/
static void SHT3X_set_repeatability(sht3x_par* par, uint16_t single_cmd)
{
    par->single_cmd = single_cmd;
}

static uint8_t SHT3X_read(sht3x_par* par)
{
    SHT3X_send_cmd16(par, par->single_cmd);

    if(par->single_cmd == SHT3X_CMD_SINGLE_LOW){
        _delay_ms(5);
    } else if(par->single_cmd == SHT3X_CMD_SINGLE_MED){
        _delay_ms(8);
    } else {
        _delay_ms(16); // High repeatability max 15.5 ms
    }

    return SHT3X_read_frame(par);
}

static void SHT3X_start_periodic(sht3x_par* par, uint16_t mps_cmd)
{
    SHT3X_send_cmd16(par, mps_cmd);
}

static uint8_t SHT3X_fetch_periodic(sht3x_par* par)
{
    par->twi->start();
    par->twi->connect(par->i2c_addr, TWI_WRITE);
    par->twi->master_write((uint8_t)(SHT3X_CMD_FETCH_DATA >> 8));
    par->twi->master_write((uint8_t)(SHT3X_CMD_FETCH_DATA & 0xFFU));
    par->twi->start(); // Repeated start before reading 6-byte frame
    par->twi->connect(par->i2c_addr, TWI_READ);

    uint8_t buf[6];
    for(uint8_t i = 0U; i < 5U; i++){
        buf[i] = par->twi->master_read(TWI_ACK);
    }
    buf[5] = par->twi->master_read(TWI_NACK);
    par->twi->stop();

    if(SHT3X_crc8(buf[0], buf[1]) != buf[2] || SHT3X_crc8(buf[3], buf[4]) != buf[5]){
        par->crc_ok = 0U;
        return 0U;
    }

    par->crc_ok        = 1U;
    par->raw_temp      = ((uint16_t)buf[0] << 8) | buf[1];
    par->raw_rh        = ((uint16_t)buf[3] << 8) | buf[4];
    par->temperature_c = -45.0f + (175.0f * ((float)par->raw_temp / 65535.0f));
    float rh           = 100.0f * ((float)par->raw_rh / 65535.0f);
    if(rh < 0.0f)   rh = 0.0f;
    if(rh > 100.0f) rh = 100.0f;
    par->humidity_rh   = rh;

    return 1U;
}

static void SHT3X_stop_periodic(sht3x_par* par)
{
    SHT3X_send_cmd16(par, SHT3X_CMD_STOP_PERIODIC);
    _delay_ms(2);
}

static void SHT3X_heater(sht3x_par* par, uint8_t enable)
{
    SHT3X_send_cmd16(par, enable ? SHT3X_CMD_HEATER_ON : SHT3X_CMD_HEATER_OFF);
}

static uint16_t SHT3X_read_status(sht3x_par* par)
{
    uint8_t buf[3];

    par->twi->start();
    par->twi->connect(par->i2c_addr, TWI_WRITE);
    par->twi->master_write((uint8_t)(SHT3X_CMD_READ_STATUS >> 8));
    par->twi->master_write((uint8_t)(SHT3X_CMD_READ_STATUS & 0xFFU));
    par->twi->start();
    par->twi->connect(par->i2c_addr, TWI_READ);
    buf[0] = par->twi->master_read(TWI_ACK);
    buf[1] = par->twi->master_read(TWI_ACK);
    buf[2] = par->twi->master_read(TWI_NACK);
    par->twi->stop();

    if(SHT3X_crc8(buf[0], buf[1]) == buf[2]){
        par->status = ((uint16_t)buf[0] << 8) | buf[1];
    }
    return par->status;
}

static void SHT3X_clear_status(sht3x_par* par)
{
    SHT3X_send_cmd16(par, SHT3X_CMD_CLEAR_STATUS);
}

static void SHT3X_soft_reset(sht3x_par* par)
{
    SHT3X_send_cmd16(par, SHT3X_CMD_SOFT_RESET);
    _delay_ms(2);
}

/*** EOF ***/

