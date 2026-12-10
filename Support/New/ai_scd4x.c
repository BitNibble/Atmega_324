/**********************************************************************
    SCD4x (Sensirion SCD40 / SCD41 True CO2, Temp & Humidity I2C Sensor)
Author:   <sergio.salazar.santos@gmail.com>
License:  GNU General Public License
Hardware: Atmega324A (TWI / I2C)
Date:     10/12/2026
**********************************************************************/
/*** Library ***/
#include "scd4x.h"

/*** Procedure & Function Declaration ***/
static void SCD4X_start_periodic(scd4x_par* par);
static void SCD4X_start_low_power(scd4x_par* par);
static void SCD4X_stop_periodic(scd4x_par* par);
static uint8_t SCD4X_data_ready(scd4x_par* par);
static uint8_t SCD4X_read(scd4x_par* par);
static void SCD4X_set_ambient_pressure(scd4x_par* par, uint16_t pressure_hpa);
static void SCD4X_set_temperature_offset(scd4x_par* par, float offset_c);
static void SCD4X_set_asc(scd4x_par* par, uint8_t enable);
static uint16_t SCD4X_perform_frc(scd4x_par* par, uint16_t target_co2_ppm);
static void SCD4X_persist_settings(scd4x_par* par);
static uint8_t SCD4X_read_serial(scd4x_par* par);

/*** Shared V-Table ***/
static scd4x_run run_setup = {
    .start_periodic         = SCD4X_start_periodic,
    .start_low_power        = SCD4X_start_low_power,
    .stop_periodic          = SCD4X_stop_periodic,
    .data_ready             = SCD4X_data_ready,
    .read                   = SCD4X_read,
    .set_ambient_pressure   = SCD4X_set_ambient_pressure,
    .set_temperature_offset = SCD4X_set_temperature_offset,
    .set_asc                = SCD4X_set_asc,
    .perform_frc            = SCD4X_perform_frc,
    .persist_settings       = SCD4X_persist_settings,
    .read_serial            = SCD4X_read_serial
};

/*** Sensirion CRC-8 (Polynomial 0x31, Init 0xFF) ***/
static uint8_t SCD4X_crc8(uint8_t msb, uint8_t lsb)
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

/*** Internal 16-Bit Command & Word I/O Helpers ***/
static void SCD4X_send_cmd(scd4x_par* par, uint16_t cmd)
{
    par->twi->start();
    par->twi->connect(par->i2c_addr, TWI_WRITE);
    par->twi->master_write((uint8_t)(cmd >> 8));
    par->twi->master_write((uint8_t)(cmd & 0xFFU));
    par->twi->stop();
}

static void SCD4X_write_cmd_word(scd4x_par* par, uint16_t cmd, uint16_t arg)
{
    uint8_t msb = (uint8_t)(arg >> 8);
    uint8_t lsb = (uint8_t)(arg & 0xFFU);
    uint8_t crc = SCD4X_crc8(msb, lsb);

    par->twi->start();
    par->twi->connect(par->i2c_addr, TWI_WRITE);
    par->twi->master_write((uint8_t)(cmd >> 8));
    par->twi->master_write((uint8_t)(cmd & 0xFFU));
    par->twi->master_write(msb);
    par->twi->master_write(lsb);
    par->twi->master_write(crc);
    par->twi->stop();
}

static uint8_t SCD4X_read_words(scd4x_par* par, uint16_t* words, uint8_t num_words)
{
    uint8_t total_bytes = (uint8_t)(num_words * 3U);
    uint8_t ok = 1U;

    par->twi->start();
    par->twi->connect(par->i2c_addr, TWI_READ);

    for(uint8_t w = 0U; w < num_words; w++){
        uint8_t msb = par->twi->master_read(TWI_ACK);
        uint8_t lsb = par->twi->master_read(TWI_ACK);
        uint8_t crc = par->twi->master_read(((w * 3U + 2U) == (total_bytes - 1U)) ? TWI_NACK : TWI_ACK);

        if(SCD4X_crc8(msb, lsb) != crc){
            ok = 0U;
        }
        words[w] = ((uint16_t)msb << 8) | lsb;
    }

    par->twi->stop();
    return ok;
}

/*** Constructor ***/
SCD4X_Handle scd4x_enable(uint8_t auto_start_periodic)
{
    SCD4X_Handle setup = {
        .par = {
            .twi              = twi(),
            .i2c_addr         = SCD4X_I2C_ADDR,
            .periodic_running = 0U,
            .serial           = {0},
            .co2_ppm          = 400U,
            .temperature_c    = 25.0f,
            .humidity_rh      = 50.0f,
            .crc_ok           = 0U
        },
        .run = &run_setup
    };

    // Ensure sensor is stopped/idle before reading serial number
    SCD4X_stop_periodic(&setup.par);
    (void)SCD4X_read_serial(&setup.par);

    if(auto_start_periodic){
        SCD4X_start_periodic(&setup.par);
    }

    return setup;
}

/*** Procedure & Function Definition ***/
static void SCD4X_start_periodic(scd4x_par* par)
{
    SCD4X_send_cmd(par, SCD4X_CMD_START_PERIODIC);
    par->periodic_running = 1U;
}

static void SCD4X_start_low_power(scd4x_par* par)
{
    SCD4X_send_cmd(par, SCD4X_CMD_START_LOW_POWER);
    par->periodic_running = 1U;
}

static void SCD4X_stop_periodic(scd4x_par* par)
{
    SCD4X_send_cmd(par, SCD4X_CMD_STOP_PERIODIC);
    _delay_ms(500); // Mandatory 500 ms command execution time
    par->periodic_running = 0U;
}

static uint8_t SCD4X_data_ready(scd4x_par* par)
{
    uint16_t status = 0U;

    SCD4X_send_cmd(par, SCD4X_CMD_GET_DATA_READY);
    _delay_ms(1);

    if(!SCD4X_read_words(par, &status, 1U)){
        return 0U;
    }
    return ((status & 0x07FFU) != 0U) ? 1U : 0U;
}

static uint8_t SCD4X_read(scd4x_par* par)
{
    uint16_t words[3] = {0};

    SCD4X_send_cmd(par, SCD4X_CMD_READ_MEASUREMENT);
    _delay_ms(1);

    if(!SCD4X_read_words(par, words, 3U)){
        par->crc_ok = 0U;
        return 0U;
    }

    par->crc_ok        = 1U;
    par->co2_ppm       = words[0];
    par->temperature_c = -45.0f + (175.0f * ((float)words[1] / 65535.0f));
    float rh           =  100.0f * ((float)words[2] / 65535.0f);

    if(rh < 0.0f)   rh = 0.0f;
    if(rh > 100.0f) rh = 100.0f;
    par->humidity_rh = rh;

    return 1U;
}

static void SCD4X_set_ambient_pressure(scd4x_par* par, uint16_t pressure_hpa)
{
    // Can be sent even while periodic measurement is running (700 .. 1200 hPa)
    if(pressure_hpa >= 700U && pressure_hpa <= 1200U){
        SCD4X_write_cmd_word(par, SCD4X_CMD_SET_AMBIENT_PRESSURE, pressure_hpa);
        _delay_ms(1);
    }
}

static void SCD4X_set_temperature_offset(scd4x_par* par, float offset_c)
{
    uint8_t was_running = par->periodic_running;
    if(was_running) SCD4X_stop_periodic(par);

    if(offset_c < 0.0f)  offset_c = 0.0f;
    if(offset_c > 20.0f) offset_c = 20.0f;
    uint16_t raw_off = (uint16_t)((offset_c * 65535.0f) / 175.0f);

    SCD4X_write_cmd_word(par, SCD4X_CMD_SET_TEMP_OFFSET, raw_off);
    _delay_ms(1);

    if(was_running) SCD4X_start_periodic(par);
}

static void SCD4X_set_asc(scd4x_par* par, uint8_t enable)
{
    uint8_t was_running = par->periodic_running;
    if(was_running) SCD4X_stop_periodic(par);

    SCD4X_write_cmd_word(par, SCD4X_CMD_SET_ASC_ENABLED, enable ? 1U : 0U);
    _delay_ms(1);

    if(was_running) SCD4X_start_periodic(par);
}

static uint16_t SCD4X_perform_frc(scd4x_par* par, uint16_t target_co2_ppm)
{
    uint8_t was_running = par->periodic_running;
    if(was_running) SCD4X_stop_periodic(par);

    uint16_t frc_correction = 0xFFFFU;
    SCD4X_write_cmd_word(par, SCD4X_CMD_PERFORM_FRC, target_co2_ppm);
    _delay_ms(400); // Mandatory 400 ms FRC duration
    (void)SCD4X_read_words(par, &frc_correction, 1U);

    if(was_running) SCD4X_start_periodic(par);
    return frc_correction; // 0xFFFF indicates FRC failed
}

static void SCD4X_persist_settings(scd4x_par* par)
{
    uint8_t was_running = par->periodic_running;
    if(was_running) SCD4X_stop_periodic(par);

    SCD4X_send_cmd(par, SCD4X_CMD_PERSIST_SETTINGS);
    _delay_ms(800); // EEPROM write duration

    if(was_running) SCD4X_start_periodic(par);
}

static uint8_t SCD4X_read_serial(scd4x_par* par)
{
    SCD4X_send_cmd(par, SCD4X_CMD_GET_SERIAL_NUMBER);
    _delay_ms(1);
    return SCD4X_read_words(par, par->serial, 3U);
}

/*** EOF ***/

