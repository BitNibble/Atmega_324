/**********************************************************************
    L3G4200D (3-Axis Digital Angular Rate Gyroscope I2C Sensor)
Author:   <sergio.salazar.santos@gmail.com>
License:  GNU General Public License
Hardware: Atmega324A (TWI / I2C)
Date:     10/12/2026
**********************************************************************/
/*** Library ***/
#include "l3g4200d.h"

/*** Procedure & Function Declaration ***/
static uint8_t L3G4200D_who_am_i(l3g4200d_par* par);
static void L3G4200D_set_range(l3g4200d_par* par, uint8_t fs_bits);
static void L3G4200D_set_odr(l3g4200d_par* par, uint8_t odr_bits);
static void L3G4200D_calibrate_gyro(l3g4200d_par* par, uint16_t samples);
static uint8_t L3G4200D_data_ready(l3g4200d_par* par);
static void L3G4200D_read(l3g4200d_par* par);
static void L3G4200D_power_down(l3g4200d_par* par, uint8_t sleep);

/*** Shared V-Table ***/
static l3g4200d_run run_setup = {
    .who_am_i       = L3G4200D_who_am_i,
    .set_range      = L3G4200D_set_range,
    .set_odr        = L3G4200D_set_odr,
    .calibrate_gyro = L3G4200D_calibrate_gyro,
    .data_ready     = L3G4200D_data_ready,
    .read           = L3G4200D_read,
    .power_down     = L3G4200D_power_down
};

/*** Internal I2C Helpers ***/
static void L3G4200D_write_reg(TWI_Handler* bus, uint8_t addr, uint8_t reg, uint8_t val)
{
    bus->start();
    bus->connect(addr, TWI_WRITE);
    bus->master_write(reg);
    bus->master_write(val);
    bus->stop();
}

static uint8_t L3G4200D_read_reg(TWI_Handler* bus, uint8_t addr, uint8_t reg)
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
L3G4200D_Handle l3g4200d_enable(uint8_t i2c_addr, uint8_t fs_bits, uint8_t odr_bits)
{
    uint8_t addr = (i2c_addr == L3G4200D_I2C_ADDR_LOW) ? L3G4200D_I2C_ADDR_LOW : L3G4200D_I2C_ADDR_HIGH;
    TWI_Handler* bus = twi();

    L3G4200D_Handle setup = {
        .par = {
            .twi         = bus,
            .i2c_addr    = addr,
            .who_am_i    = L3G4200D_read_reg(bus, addr, L3G4200D_REG_WHO_AM_I),
            .ctrl1       = (uint8_t)((odr_bits & 0xC0U) | 0x0FU), // PD=1 (Normal), Zen=1, Yen=1, Xen=1
            .fs_bits     = (fs_bits & 0x30U),
            .dps_per_lsb = 0.00875f,
            .raw_x       = 0,
            .raw_y       = 0,
            .raw_z       = 0,
            .bias_x      = 0,
            .bias_y      = 0,
            .bias_z      = 0,
            .gx_dps      = 0.0f,
            .gy_dps      = 0.0f,
            .gz_dps      = 0.0f,
            .temp_c      = 25
        },
        .run = &run_setup
    };

    L3G4200D_write_reg(bus, addr, L3G4200D_REG_CTRL_REG1, setup.par.ctrl1);
    L3G4200D_set_range(&setup.par, setup.par.fs_bits);
    _delay_ms(15);
    L3G4200D_read(&setup.par);

    return setup;
}

/*** Procedure & Function Definition ***/
static uint8_t L3G4200D_who_am_i(l3g4200d_par* par)
{
    par->who_am_i = L3G4200D_read_reg(par->twi, par->i2c_addr, L3G4200D_REG_WHO_AM_I);
    return par->who_am_i;
}

static void L3G4200D_set_range(l3g4200d_par* par, uint8_t fs_bits)
{
    par->fs_bits = (fs_bits & 0x30U);

    switch(par->fs_bits){
        case L3G4200D_FS_500DPS:  par->dps_per_lsb = 0.01750f; break;
        case L3G4200D_FS_2000DPS: par->dps_per_lsb = 0.07000f; break;
        case L3G4200D_FS_250DPS:
        default:                  par->dps_per_lsb = 0.00875f; break;
    }

    // Bit 7 (BDU = 1) prevents MSB/LSB tearing during multi-byte reads
    L3G4200D_write_reg(par->twi, par->i2c_addr, L3G4200D_REG_CTRL_REG4, (uint8_t)(0x80U | par->fs_bits));
}

static void L3G4200D_set_odr(l3g4200d_par* par, uint8_t odr_bits)
{
    par->ctrl1 = (uint8_t)((par->ctrl1 & ~0xC0U) | (odr_bits & 0xC0U));
    L3G4200D_write_reg(par->twi, par->i2c_addr, L3G4200D_REG_CTRL_REG1, par->ctrl1);
}

static uint8_t L3G4200D_data_ready(l3g4200d_par* par)
{
    uint8_t st = L3G4200D_read_reg(par->twi, par->i2c_addr, L3G4200D_REG_STATUS_REG);
    return (st & (1U << 3)) ? 1U : 0U; // ZYXDA = bit 3
}

static void L3G4200D_read(l3g4200d_par* par)
{
    uint8_t buf[8];

    // Burst read 8 bytes from OUT_TEMP (0x26) through OUT_Z_H (0x2D) using auto-increment MSB
    par->twi->start();
    par->twi->connect(par->i2c_addr, TWI_WRITE);
    par->twi->master_write((uint8_t)(L3G4200D_REG_OUT_TEMP | L3G4200D_AUTO_INCREMENT));
    par->twi->start();
    par->twi->connect(par->i2c_addr, TWI_READ);

    for(uint8_t i = 0U; i < 7U; i++){
        buf[i] = par->twi->master_read(TWI_ACK);
    }
    buf[7] = par->twi->master_read(TWI_NACK);
    par->twi->stop();

    par->temp_c = (int8_t)buf[0];
    par->raw_x  = (int16_t)(((uint16_t)buf[3] << 8) | buf[2]);
    par->raw_y  = (int16_t)(((uint16_t)buf[5] << 8) | buf[4]);
    par->raw_z  = (int16_t)(((uint16_t)buf[7] << 8) | buf[6]);

    par->gx_dps = (float)(par->raw_x - par->bias_x) * par->dps_per_lsb;
    par->gy_dps = (float)(par->raw_y - par->bias_y) * par->dps_per_lsb;
    par->gz_dps = (float)(par->raw_z - par->bias_z) * par->dps_per_lsb;
}

static void L3G4200D_calibrate_gyro(l3g4200d_par* par, uint16_t samples)
{
    if(samples == 0U) samples = 100U;
    int32_t sx = 0, sy = 0, sz = 0;

    par->bias_x = 0;
    par->bias_y = 0;
    par->bias_z = 0;

    for(uint16_t i = 0U; i < samples; i++){
        L3G4200D_read(par);
        sx += par->raw_x;
        sy += par->raw_y;
        sz += par->raw_z;
        _delay_ms(5);
    }

    par->bias_x = (int16_t)(sx / (int32_t)samples);
    par->bias_y = (int16_t)(sy / (int32_t)samples);
    par->bias_z = (int16_t)(sz / (int32_t)samples);
}

static void L3G4200D_power_down(l3g4200d_par* par, uint8_t sleep)
{
    if(sleep) par->ctrl1 &= (uint8_t)~(1U << 3); // Clear PD bit -> Power-Down mode
    else      par->ctrl1 |=  (1U << 3);          // Set PD bit   -> Normal mode
    L3G4200D_write_reg(par->twi, par->i2c_addr, L3G4200D_REG_CTRL_REG1, par->ctrl1);
}

/*** EOF ***/

