/**********************************************************************
    MAX31865 (PT100 / PT1000 Precision RTD Temperature SPI Sensor)
Author:   <sergio.salazar.santos@gmail.com>
License:  GNU General Public License
Hardware: Atmega324A (SPI Mode 1 / Mode 3)
Date:     10/12/2026
**********************************************************************/
/*** Library ***/
#include "max31865.h"

// Callendar-Van Dusen IEC 60751 Coefficients
#define CVD_A  3.9083e-3f
#define CVD_B -5.775e-7f

/*** Procedure & Function Declaration ***/
static uint16_t MAX31865_read_raw(max31865_par* par);
static float MAX31865_read_resistance(max31865_par* par);
static float MAX31865_read_temperature(max31865_par* par);
static uint8_t MAX31865_read_fault(max31865_par* par);
static void MAX31865_clear_fault(max31865_par* par);
static void MAX31865_set_filter_50hz(max31865_par* par, uint8_t enable_50hz);

/*** Shared V-Table ***/
static max31865_run run_setup = {
    .read_raw         = MAX31865_read_raw,
    .read_resistance  = MAX31865_read_resistance,
    .read_temperature = MAX31865_read_temperature,
    .read_fault       = MAX31865_read_fault,
    .clear_fault      = MAX31865_clear_fault,
    .set_filter_50hz  = MAX31865_set_filter_50hz
};

/*** Internal SPI Chip-Select & Register Helpers ***/
static inline void MAX31865_cs_low(max31865_par* par)
{
    par->spi->mode(SPI_MODE1); // MAX31865 uses CPOL=0, CPHA=1 (or Mode 3)
    par->cs_gpio->port.var &= ~par->cs_mask;
}

static inline void MAX31865_cs_high(max31865_par* par)
{
    par->cs_gpio->port.var |= par->cs_mask;
}

static void MAX31865_write_reg(max31865_par* par, uint8_t reg, uint8_t val)
{
    MAX31865_cs_low(par);
    par->spi->write((uint8_t)(reg | MAX31865_WRITE_MASK));
    par->spi->write(val);
    MAX31865_cs_high(par);
}

static uint8_t MAX31865_read_reg(max31865_par* par, uint8_t reg)
{
    MAX31865_cs_low(par);
    par->spi->write((uint8_t)(reg & 0x7FU));
    uint8_t val = par->spi->read();
    MAX31865_cs_high(par);
    return val;
}

static uint8_t MAX31865_base_config(max31865_par* par)
{
    uint8_t cfg = 0x00U;
    if(par->wire_mode == MAX31865_3WIRE) cfg |= MAX31865_CFG_3WIRE;
    if(par->filter_50hz)                 cfg |= MAX31865_CFG_50HZ_FILTER;
    return cfg;
}

/*** Constructor ***/
MAX31865_Handle max31865_enable(
    Atmega324A_GpioRegister* cs_gpio,
    uint8_t cs_bit,
    uint8_t wire_mode,
    float r0_ohms,
    float rref_ohms
)
{
    uint8_t mask = (uint8_t)(1U << (cs_bit & 0x07));

    cs_gpio->ddr.var  |= mask;
    cs_gpio->port.var |= mask; // CS idle HIGH

    MAX31865_Handle setup = {
        .par = {
            .spi             = spi(),
            .cs_gpio         = cs_gpio,
            .cs_mask         = mask,
            .wire_mode       = (wire_mode == MAX31865_3WIRE) ? MAX31865_3WIRE : MAX31865_2WIRE,
            .filter_50hz     = 1U, // Default 50 Hz mains rejection
            .r0_ohms         = (r0_ohms   > 0.0f) ? r0_ohms   : MAX31865_PT100_R0,
            .rref_ohms       = (rref_ohms > 0.0f) ? rref_ohms : MAX31865_PT100_RREF,
            .raw_rtd         = 0U,
            .resistance_ohms = 0.0f,
            .temperature_c   = 0.0f,
            .fault_status    = 0U
        },
        .run = &run_setup
    };

    MAX31865_clear_fault(&setup.par);
    return setup;
}

/*** Procedure & Function Definition ***/
static uint16_t MAX31865_read_raw(max31865_par* par)
{
    uint8_t cfg = MAX31865_base_config(par);

    // 1. Enable VBIAS and wait 10 ms for RC input filter capacitor to charge
    MAX31865_write_reg(par, MAX31865_REG_CONFIG, (uint8_t)(cfg | MAX31865_CFG_VBIAS));
    _delay_ms(10);

    // 2. Trigger 1-Shot conversion and wait 65 ms (50 Hz filter max conversion = 62.5 ms)
    MAX31865_write_reg(par, MAX31865_REG_CONFIG, (uint8_t)(cfg | MAX31865_CFG_VBIAS | MAX31865_CFG_1SHOT));
    _delay_ms(65);

    // 3. Burst read RTD_MSB (0x01) and RTD_LSB (0x02)
    MAX31865_cs_low(par);
    par->spi->write(MAX31865_REG_RTD_MSB);
    uint8_t msb = par->spi->read();
    uint8_t lsb = par->spi->read();
    MAX31865_cs_high(par);

    // 4. Turn VBIAS OFF between readings to prevent RTD self-heating
    MAX31865_write_reg(par, MAX31865_REG_CONFIG, cfg);

    uint16_t rtd16 = ((uint16_t)msb << 8) | lsb;
    if(rtd16 & 0x0001U){
        // D0 = 1 indicates hardware fault; read fault status register
        par->fault_status = MAX31865_read_reg(par, MAX31865_REG_FAULT_STAT);
    }

    par->raw_rtd = (uint16_t)(rtd16 >> 1); // Upper 15 bits hold RTD ADC code
    return par->raw_rtd;
}

static float MAX31865_read_resistance(max31865_par* par)
{
    uint16_t code = MAX31865_read_raw(par);
    par->resistance_ohms = ((float)code * par->rref_ohms) / 32768.0f;
    return par->resistance_ohms;
}

static float MAX31865_read_temperature(max31865_par* par)
{
    float rt = MAX31865_read_resistance(par);

    // Callendar-Van Dusen exact quadratic formula for T >= 0 °C
    float z1 = -CVD_A;
    float z2 = (CVD_A * CVD_A) - (4.0f * CVD_B);
    float z3 = (4.0f * CVD_B) / par->r0_ohms;
    float z4 = 2.0f * CVD_B;

    float temp = z2 + (z3 * rt);
    if(temp >= 0.0f){
        temp = (sqrtf(temp) + z1) / z4;
    }

    // For T < 0 °C, apply standard IEC 60751 polynomial fit on normalized R
    if(temp < 0.0f){
        float r_norm = (rt / par->r0_ohms) * 100.0f;
        float r2 = r_norm * r_norm;
        float r3 = r2 * r_norm;
        float r4 = r3 * r_norm;
        temp = -242.02f + (2.2228f * r_norm) + (2.5859e-3f * r2) - (4.8260e-6f * r3) - (2.8183e-8f * r4);
    }

    par->temperature_c = temp;
    return par->temperature_c;
}

static uint8_t MAX31865_read_fault(max31865_par* par)
{
    par->fault_status = MAX31865_read_reg(par, MAX31865_REG_FAULT_STAT);
    return par->fault_status;
}

static void MAX31865_clear_fault(max31865_par* par)
{
    uint8_t cfg = MAX31865_base_config(par);
    MAX31865_write_reg(par, MAX31865_REG_CONFIG, (uint8_t)(cfg | MAX31865_CFG_FAULT_CLEAR));
    par->fault_status = 0U;
}

static void MAX31865_set_filter_50hz(max31865_par* par, uint8_t enable_50hz)
{
    par->filter_50hz = enable_50hz ? 1U : 0U;
    MAX31865_write_reg(par, MAX31865_REG_CONFIG, MAX31865_base_config(par));
}

/*** EOF ***/

