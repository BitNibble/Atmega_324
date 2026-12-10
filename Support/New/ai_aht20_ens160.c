/**********************************************************************
    AHT20 + ENS160 (Digital Temp/Humidity + Air Quality eCO2/TVOC)
Author:   <sergio.salazar.santos@gmail.com>
License:  GNU General Public License
Hardware: Atmega324A (TWI / I2C)
Date:     10/12/2026
**********************************************************************/
/*** Library ***/
#include "aht20_ens160.h"

/*** Procedure & Function Declaration ***/
static uint8_t AHT20_ENS160_read_aht20(aht20_ens160_par* par);
static void AHT20_ENS160_compensate(aht20_ens160_par* par, float temp_c, float rh);
static uint8_t AHT20_ENS160_read_ens160(aht20_ens160_par* par);
static void AHT20_ENS160_read_all(aht20_ens160_par* par);
static void AHT20_ENS160_set_mode(aht20_ens160_par* par, uint8_t opmode);

/*** Shared V-Table ***/
static aht20_ens160_run run_setup = {
    .read_aht20        = AHT20_ENS160_read_aht20,
    .compensate_ens160 = AHT20_ENS160_compensate,
    .read_ens160       = AHT20_ENS160_read_ens160,
    .read_all          = AHT20_ENS160_read_all,
    .set_mode          = AHT20_ENS160_set_mode
};

/*** Internal CRC-8 (Polynomial 0x31, Init 0xFF for AHT20) ***/
static uint8_t AHT20_crc8(const uint8_t* data, uint8_t len)
{
    uint8_t crc = 0xFFU;
    for(uint8_t i = 0U; i < len; i++){
        crc ^= data[i];
        for(uint8_t b = 0U; b < 8U; b++){
            if(crc & 0x80U) crc = (uint8_t)((crc << 1) ^ 0x31U);
            else            crc = (uint8_t)(crc << 1);
        }
    }
    return crc;
}

/*** Internal I2C Helpers ***/
static void ENS160_write_reg(TWI_Handler* bus, uint8_t addr, uint8_t reg, uint8_t val)
{
    bus->start();
    bus->connect(addr, TWI_WRITE);
    bus->master_write(reg);
    bus->master_write(val);
    bus->stop();
}

static uint8_t ENS160_read_reg(TWI_Handler* bus, uint8_t addr, uint8_t reg)
{
    bus->start();
    bus->connect(addr, TWI_WRITE);
    bus->master_write(reg);
    bus->start();
    bus->connect(addr, TWI_READ);
    uint8_t val = bus->master_read(TWI_NACK);
    bus->stop();
    return val;
}

/*** Constructor ***/
AHT20_ENS160_Handle aht20_ens160_enable(uint8_t ens_addr)
{
    uint8_t e_addr = (ens_addr == ENS160_I2C_ADDR_LOW) ? ENS160_I2C_ADDR_LOW : ENS160_I2C_ADDR_HIGH;
    TWI_Handler* bus = twi();

    AHT20_ENS160_Handle setup = {
        .par = {
            .twi         = bus,
            .aht_addr    = AHT20_I2C_ADDR,
            .ens_addr    = e_addr,
            .ens_part_id = 0U,
            .data        = {25.0f, 50.0f, 1U, 0U, 400U, ENS160_VALID_STARTUP, 0U}
        },
        .run = &run_setup
    };

    // 1. Initialize AHT20 (send calibration command 0xBE 0x08 0x00)
    _delay_ms(40);
    bus->start();
    bus->connect(AHT20_I2C_ADDR, TWI_WRITE);
    bus->master_write(AHT20_CMD_INIT);
    bus->master_write(0x08U);
    bus->master_write(0x00U);
    bus->stop();
    _delay_ms(10);

    // 2. Initialize ENS160: Read Part ID (0x0160) & switch to Standard Gas Sensing Mode (0x02)
    bus->start();
    bus->connect(e_addr, TWI_WRITE);
    bus->master_write(ENS160_REG_PART_ID);
    bus->start();
    bus->connect(e_addr, TWI_READ);
    uint8_t id_l = bus->master_read(TWI_ACK);
    uint8_t id_h = bus->master_read(TWI_NACK);
    bus->stop();

    setup.par.ens_part_id = ((uint16_t)id_h << 8) | id_l;
    AHT20_ENS160_set_mode(&setup.par, ENS160_OPMODE_STANDARD);
    _delay_ms(20);

    AHT20_ENS160_read_all(&setup.par);
    return setup;
}

/*** Procedure & Function Definition ***/
static uint8_t AHT20_ENS160_read_aht20(aht20_ens160_par* par)
{
    uint8_t raw[7];

    // Trigger AHT20 measurement (0xAC 0x33 0x00)
    par->twi->start();
    par->twi->connect(par->aht_addr, TWI_WRITE);
    par->twi->master_write(AHT20_CMD_TRIGGER);
    par->twi->master_write(0x33U);
    par->twi->master_write(0x00U);
    par->twi->stop();

    _delay_ms(80); // AHT20 measurement time (~75 ms)

    par->twi->start();
    par->twi->connect(par->aht_addr, TWI_READ);
    for(uint8_t i = 0U; i < 6U; i++){
        raw[i] = par->twi->master_read(TWI_ACK);
    }
    raw[6] = par->twi->master_read(TWI_NACK);
    par->twi->stop();

    // Verify CRC-8 over first 6 bytes
    if(AHT20_crc8(raw, 6U) != raw[6]){
        par->data.aht_crc_ok = 0U;
        return 0U;
    }
    par->data.aht_crc_ok = 1U;

    // 20-bit Humidity: raw[1], raw[2], upper nibble of raw[3]
    uint32_t raw_rh = ((uint32_t)raw[1] << 12) | ((uint32_t)raw[2] << 4) | ((uint32_t)(raw[3] >> 4));
    par->data.humidity_rh = ((float)raw_rh / 1048576.0f) * 100.0f;

    // 20-bit Temperature: lower nibble of raw[3], raw[4], raw[5]
    uint32_t raw_t = (((uint32_t)raw[3] & 0x0FUL) << 16) | ((uint32_t)raw[4] << 8) | (uint32_t)raw[5];
    par->data.temperature_c = (((float)raw_t / 1048576.0f) * 200.0f) - 50.0f;

    return 1U;
}

static void AHT20_ENS160_compensate(aht20_ens160_par* par, float temp_c, float rh)
{
    // ENS160 expects TEMP_IN = (Temp_C + 273.15) * 64, RH_IN = RH * 512 (little-endian)
    uint16_t t_in  = (uint16_t)((temp_c + 273.15f) * 64.0f);
    uint16_t rh_in = (uint16_t)(rh * 512.0f);

    par->twi->start();
    par->twi->connect(par->ens_addr, TWI_WRITE);
    par->twi->master_write(ENS160_REG_TEMP_IN);
    par->twi->master_write((uint8_t)(t_in  & 0xFFU));
    par->twi->master_write((uint8_t)(t_in  >> 8));
    par->twi->master_write((uint8_t)(rh_in & 0xFFU));
    par->twi->master_write((uint8_t)(rh_in >> 8));
    par->twi->stop();
}

static uint8_t AHT20_ENS160_read_ens160(aht20_ens160_par* par)
{
    uint8_t status = ENS160_read_reg(par->twi, par->ens_addr, ENS160_REG_DATA_STATUS);
    par->data.validity = (uint8_t)((status >> 2) & 0x03U);

    // Check NEWDAT bit (bit 1 of DATA_STATUS)
    if(!(status & (1U << 1))){
        return 0U;
    }

    // Burst read DATA_AQI (0x21), DATA_TVOC (0x22..0x23), DATA_ECO2 (0x24..0x25)
    par->twi->start();
    par->twi->connect(par->ens_addr, TWI_WRITE);
    par->twi->master_write(ENS160_REG_DATA_AQI);
    par->twi->start();
    par->twi->connect(par->ens_addr, TWI_READ);

    uint8_t aqi    = par->twi->master_read(TWI_ACK);
    uint8_t tvoc_l = par->twi->master_read(TWI_ACK);
    uint8_t tvoc_h = par->twi->master_read(TWI_ACK);
    uint8_t eco2_l = par->twi->master_read(TWI_ACK);
    uint8_t eco2_h = par->twi->master_read(TWI_NACK);
    par->twi->stop();

    par->data.aqi      = (uint8_t)(aqi & 0x07U);
    par->data.tvoc_ppb = ((uint16_t)tvoc_h << 8) | tvoc_l;
    par->data.eco2_ppm = ((uint16_t)eco2_h << 8) | eco2_l;

    return 1U;
}

static void AHT20_ENS160_read_all(aht20_ens160_par* par)
{
    if(AHT20_ENS160_read_aht20(par)){
        AHT20_ENS160_compensate(par, par->data.temperature_c, par->data.humidity_rh);
    }
    (void)AHT20_ENS160_read_ens160(par);
}

static void AHT20_ENS160_set_mode(aht20_ens160_par* par, uint8_t opmode)
{
    ENS160_write_reg(par->twi, par->ens_addr, ENS160_REG_OPMODE, opmode);
}

/*** EOF ***/

