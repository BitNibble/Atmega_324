/**********************************************************************
    SHT4x (SHT40 / SHT41 / SHT45 High-Accuracy Temp & Humidity I2C Sensor)
Author:   <sergio.salazar.santos@gmail.com>
License:  GNU General Public License
Hardware: Atmega324A (TWI / I2C)
Date:     10/12/2026
**********************************************************************/
/*** Library ***/
#include "sht4x.h"

/*** Procedure & Function Declaration ***/
static void SHT4X_set_precision(sht4x_par* par, uint8_t precision_cmd);
static uint8_t SHT4X_read(sht4x_par* par);
static uint8_t SHT4X_heater_pulse(sht4x_par* par, uint8_t heat_cmd);
static uint32_t SHT4X_read_serial(sht4x_par* par);
static void SHT4X_soft_reset(sht4x_par* par);

/*** Shared V-Table ***/
static sht4x_run run_setup = {
    .set_precision = SHT4X_set_precision,
    .read          = SHT4X_read,
    .heater_pulse  = SHT4X_heater_pulse,
    .read_serial   = SHT4X_read_serial,
    .soft_reset    = SHT4X_soft_reset
};

/*** Sensirion CRC-8 (Polynomial 0x31, Init 0xFF) ***/
static uint8_t SHT4X_crc8(uint8_t msb, uint8_t lsb)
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

/*** Internal 6-Byte Measurement Parser ***/
static uint8_t SHT4X_read_frame(sht4x_par* par)
{
    uint8_t buf[6];

    par->twi->start();
    par->twi->connect(par->i2c_addr, TWI_READ);
    for(uint8_t i = 0U; i < 5U; i++){
        buf[i] = par->twi->master_read(TWI_ACK);
    }
    buf[5] = par->twi->master_read(TWI_NACK);
    par->twi->stop();

    if(SHT4X_crc8(buf[0], buf[1]) != buf[2] || SHT4X_crc8(buf[3], buf[4]) != buf[5]){
        par->crc_ok = 0U;
        return 0U;
    }

    par->crc_ok   = 1U;
    par->raw_temp = ((uint16_t)buf[0] << 8) | buf[1];
    par->raw_rh   = ((uint16_t)buf[3] << 8) | buf[4];

    // Sensirion datasheet conversion equations
    par->temperature_c = -45.0f + (175.0f * ((float)par->raw_temp / 65535.0f));
    float rh           = -6.0f  + (125.0f * ((float)par->raw_rh   / 65535.0f));

    if(rh < 0.0f)   rh = 0.0f;
    if(rh > 100.0f) rh = 100.0f;
    par->humidity_rh = rh;

    return 1U;
}

/*** Constructor ***/
SHT4X_Handle sht4x_enable(uint8_t i2c_addr, uint8_t precision_cmd)
{
    uint8_t addr = (i2c_addr == SHT4X_I2C_ADDR_ALT) ? SHT4X_I2C_ADDR_ALT : SHT4X_I2C_ADDR_DEFAULT;
    uint8_t cmd  = precision_cmd ? precision_cmd : SHT4X_CMD_MEAS_HIGH_PREC;

    SHT4X_Handle setup = {
        .par = {
            .twi           = twi(),
            .i2c_addr      = addr,
            .precision_cmd = cmd,
            .serial_number = 0UL,
            .raw_temp      = 0U,
            .raw_rh        = 0U,
            .temperature_c = 25.0f,
            .humidity_rh   = 50.0f,
            .crc_ok        = 0U
        },
        .run = &run_setup
    };

    SHT4X_soft_reset(&setup.par);
    (void)SHT4X_read_serial(&setup.par);
    (void)SHT4X_read(&setup.par);

    return setup;
}

/*** Procedure & Function Definition ***/
static void SHT4X_set_precision(sht4x_par* par, uint8_t precision_cmd)
{
    par->precision_cmd = precision_cmd;
}

static uint8_t SHT4X_read(sht4x_par* par)
{
    par->twi->start();
    par->twi->connect(par->i2c_addr, TWI_WRITE);
    par->twi->master_write(par->precision_cmd);
    par->twi->stop();

    if(par->precision_cmd == SHT4X_CMD_MEAS_LOW_PREC){
        _delay_ms(2);
    } else if(par->precision_cmd == SHT4X_CMD_MEAS_MED_PREC){
        _delay_ms(5);
    } else {
        _delay_ms(10); // High precision max 8.3 ms
    }

    return SHT4X_read_frame(par);
}

static uint8_t SHT4X_heater_pulse(sht4x_par* par, uint8_t heat_cmd)
{
    par->twi->start();
    par->twi->connect(par->i2c_addr, TWI_WRITE);
    par->twi->master_write(heat_cmd);
    par->twi->stop();

    // 1.0 s heater commands vs 0.1 s heater commands
    if(heat_cmd == SHT4X_CMD_HEAT_200MW_1S ||
       heat_cmd == SHT4X_CMD_HEAT_110MW_1S ||
       heat_cmd == SHT4X_CMD_HEAT_20MW_1S){
        _delay_ms(1015);
    } else {
        _delay_ms(115);
    }

    return SHT4X_read_frame(par);
}

static uint32_t SHT4X_read_serial(sht4x_par* par)
{
    uint8_t buf[6];

    par->twi->start();
    par->twi->connect(par->i2c_addr, TWI_WRITE);
    par->twi->master_write(SHT4X_CMD_READ_SERIAL);
    par->twi->stop();
    _delay_ms(1);

    par->twi->start();
    par->twi->connect(par->i2c_addr, TWI_READ);
    for(uint8_t i = 0U; i < 5U; i++){
        buf[i] = par->twi->master_read(TWI_ACK);
    }
    buf[5] = par->twi->master_read(TWI_NACK);
    par->twi->stop();

    if(SHT4X_crc8(buf[0], buf[1]) == buf[2] && SHT4X_crc8(buf[3], buf[4]) == buf[5]){
        par->serial_number = ((uint32_t)buf[0] << 24) |
                             ((uint32_t)buf[1] << 16) |
                             ((uint32_t)buf[3] << 8)  |
                             (uint32_t)buf[4];
    }

    return par->serial_number;
}

static void SHT4X_soft_reset(sht4x_par* par)
{
    par->twi->start();
    par->twi->connect(par->i2c_addr, TWI_WRITE);
    par->twi->master_write(SHT4X_CMD_SOFT_RESET);
    par->twi->stop();
    _delay_ms(2);
}

/*** EOF ***/

