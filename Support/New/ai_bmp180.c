/**********************************************************************
    BMP180 (GY-68 Barometric Pressure, Temperature & Altitude I2C Sensor)
Author:   <sergio.salazar.santos@gmail.com>
License:  GNU General Public License
Hardware: Atmega324A (TWI / I2C)
Date:     10/12/2026
**********************************************************************/
/*** Library ***/
#include "bmp180.h"

/*** Procedure & Function Declaration ***/
static uint8_t BMP180_chip_id(bmp180_par* par);
static void BMP180_set_oss(bmp180_par* par, uint8_t oss);
static void BMP180_set_sea_level_pa(bmp180_par* par, float pa);
static float BMP180_read_temperature(bmp180_par* par);
static int32_t BMP180_read_pressure(bmp180_par* par);
static void BMP180_read_all(bmp180_par* par);
static void BMP180_soft_reset(bmp180_par* par);

/*** Shared V-Table ***/
static bmp180_run run_setup = {
    .chip_id          = BMP180_chip_id,
    .set_oss          = BMP180_set_oss,
    .set_sea_level_pa = BMP180_set_sea_level_pa,
    .read_temperature = BMP180_read_temperature,
    .read_pressure    = BMP180_read_pressure,
    .read_all         = BMP180_read_all,
    .soft_reset       = BMP180_soft_reset
};

/*** Internal I2C Helpers ***/
static void BMP180_write_reg(uint8_t addr, uint8_t reg, uint8_t val)
{
    twi()->start();
    twi()->connect(addr, TWI_WRITE);
    twi()->master_write(reg);
    twi()->master_write(val);
    twi()->stop();
}

static uint8_t BMP180_read_reg(uint8_t addr, uint8_t reg)
{
    twi()->start();
    twi()->connect(addr, TWI_WRITE);
    twi()->master_write(reg);
    twi()->start();
    twi()->connect(addr, TWI_READ);
    uint8_t val = twi()->master_read(TWI_NACK);
    twi()->stop();
    return val;
}

static void BMP180_read_calibration(bmp180_par* par)
{
    uint8_t raw[22];

    twi()->start();
    twi()->connect(par->i2c_addr, TWI_WRITE);
    twi()->master_write(BMP180_REG_CAL_START);
    twi()->start();
    twi()->connect(par->i2c_addr, TWI_READ);

    for(uint8_t i = 0U; i < 21U; i++){
        raw[i] = twi()->master_read(TWI_ACK);
    }
    raw[21] = twi()->master_read(TWI_NACK);
    twi()->stop();

    par->cal.ac1 = (int16_t)(((uint16_t)raw[0]  << 8) | raw[1]);
    par->cal.ac2 = (int16_t)(((uint16_t)raw[2]  << 8) | raw[3]);
    par->cal.ac3 = (int16_t)(((uint16_t)raw[4]  << 8) | raw[5]);
    par->cal.ac4 = (uint16_t)(((uint16_t)raw[6] << 8) | raw[7]);
    par->cal.ac5 = (uint16_t)(((uint16_t)raw[8] << 8) | raw[9]);
    par->cal.ac6 = (uint16_t)(((uint16_t)raw[10] << 8) | raw[11]);
    par->cal.b1  = (int16_t)(((uint16_t)raw[12] << 8) | raw[13]);
    par->cal.b2  = (int16_t)(((uint16_t)raw[14] << 8) | raw[15]);
    par->cal.mb  = (int16_t)(((uint16_t)raw[16] << 8) | raw[17]);
    par->cal.mc  = (int16_t)(((uint16_t)raw[18] << 8) | raw[19]);
    par->cal.md  = (int16_t)(((uint16_t)raw[20] << 8) | raw[21]);
}

/*** Constructor ***/
BMP180_Handle bmp180_enable(uint8_t oss)
{
    BMP180_Handle setup = {
        .par = {
            .i2c_addr      = BMP180_I2C_ADDR,
            .oss           = (oss <= 3U) ? oss : BMP180_OSS_STANDARD,
            .cal           = {0},
            .b5            = 0L,
            .pressure_pa   = 101325L,
            .pressure_hpa  = 1013.25f,
            .temperature_c = 25.0f,
            .sea_level_pa  = 101325.0f,
            .altitude_m    = 0.0f
        },
        .run = &run_setup
    };

    BMP180_read_calibration(&setup.par);
    BMP180_read_all(&setup.par);
    return setup;
}

/*** Procedure & Function Definition ***/
static uint8_t BMP180_chip_id(bmp180_par* par)
{
    return BMP180_read_reg(par->i2c_addr, BMP180_REG_CHIP_ID);
}

static void BMP180_set_oss(bmp180_par* par, uint8_t oss)
{
    if(oss <= 3U){
        par->oss = oss;
    }
}

static void BMP180_set_sea_level_pa(bmp180_par* par, float pa)
{
    if(pa > 80000.0f && pa < 110000.0f){
        par->sea_level_pa = pa;
    }
}

static float BMP180_read_temperature(bmp180_par* par)
{
    BMP180_write_reg(par->i2c_addr, BMP180_REG_CTRL_MEAS, BMP180_CMD_TEMP);
    _delay_ms(5); // Max 4.5 ms conversion time

    twi()->start();
    twi()->connect(par->i2c_addr, TWI_WRITE);
    twi()->master_write(BMP180_REG_OUT_MSB);
    twi()->start();
    twi()->connect(par->i2c_addr, TWI_READ);
    uint8_t msb = twi()->master_read(TWI_ACK);
    uint8_t lsb = twi()->master_read(TWI_NACK);
    twi()->stop();

    int32_t ut = (int32_t)(((uint16_t)msb << 8) | lsb);

    // Bosch Datasheet Temperature Compensation Equations
    int32_t x1 = ((ut - (int32_t)par->cal.ac6) * (int32_t)par->cal.ac5) >> 15;
    int32_t denom = x1 + (int32_t)par->cal.md;
    if(denom == 0L) denom = 1L;
    int32_t x2 = ((int32_t)par->cal.mc << 11) / denom;
    par->b5 = x1 + x2;

    int32_t t_tenths = (par->b5 + 8L) >> 4;
    par->temperature_c = (float)t_tenths * 0.1f;
    return par->temperature_c;
}

static int32_t BMP180_read_pressure(bmp180_par* par)
{
    uint8_t oss = par->oss;

    BMP180_write_reg(par->i2c_addr, BMP180_REG_CTRL_MEAS, (uint8_t)(BMP180_CMD_PRESS_BASE + (oss << 6)));

    switch(oss){
        case BMP180_OSS_ULTRA_LOW:  _delay_ms(5);  break;
        case BMP180_OSS_STANDARD:   _delay_ms(8);  break;
        case BMP180_OSS_HIGH_RES:   _delay_ms(14); break;
        case BMP180_OSS_ULTRA_HIGH:
        default:                    _delay_ms(26); break;
    }

    twi()->start();
    twi()->connect(par->i2c_addr, TWI_WRITE);
    twi()->master_write(BMP180_REG_OUT_MSB);
    twi()->start();
    twi()->connect(par->i2c_addr, TWI_READ);
    uint8_t msb  = twi()->master_read(TWI_ACK);
    uint8_t lsb  = twi()->master_read(TWI_ACK);
    uint8_t xlsb = twi()->master_read(TWI_NACK);
    twi()->stop();

    int32_t up = (int32_t)((((uint32_t)msb << 16) | ((uint32_t)lsb << 8) | (uint32_t)xlsb) >> (8U - oss));

    // Bosch Datasheet Pressure Compensation Equations
    int32_t b6 = par->b5 - 4000L;
    int32_t x1 = ((int32_t)par->cal.b2 * ((b6 * b6) >> 12)) >> 11;
    int32_t x2 = ((int32_t)par->cal.ac2 * b6) >> 11;
    int32_t x3 = x1 + x2;
    int32_t b3 = ((((int32_t)par->cal.ac1 * 4L + x3) << oss) + 2L) >> 2;

    x1 = ((int32_t)par->cal.ac3 * b6) >> 13;
    x2 = ((int32_t)par->cal.b1 * ((b6 * b6) >> 12)) >> 16;
    x3 = ((x1 + x2) + 2L) >> 2;
    uint32_t b4 = ((uint32_t)par->cal.ac4 * (uint32_t)(x3 + 32768L)) >> 15;
    uint32_t b7 = ((uint32_t)up - (uint32_t)b3) * (50000UL >> oss);

    int32_t p;
    if(b4 == 0UL) b4 = 1UL;
    if(b7 < 0x80000000UL){
        p = (int32_t)((b7 * 2UL) / b4);
    } else {
        p = (int32_t)((b7 / b4) * 2UL);
    }

    x1 = (p >> 8) * (p >> 8);
    x1 = (x1 * 3038L) >> 16;
    x2 = (-7357L * p) >> 16;
    p  = p + ((x1 + x2 + 3791L) >> 4);

    par->pressure_pa  = p;
    par->pressure_hpa = (float)p * 0.01f;
    par->altitude_m   = 44330.0f * (1.0f - powf(par->pressure_hpa / (par->sea_level_pa * 0.01f), 0.190295f));

    return p;
}

static void BMP180_read_all(bmp180_par* par)
{
    (void)BMP180_read_temperature(par);
    (void)BMP180_read_pressure(par);
}

static void BMP180_soft_reset(bmp180_par* par)
{
    BMP180_write_reg(par->i2c_addr, BMP180_REG_SOFT_RESET, 0xB6U);
    _delay_ms(10);
}

/*** EOF ***/

