/**********************************************************************
    BNO055 (Bosch GY-BNO055 9-DOF Absolute Orientation I2C IMU)
Author:   <sergio.salazar.santos@gmail.com>
License:  GNU General Public License
Hardware: Atmega324A (TWI / I2C)
Date:     10/12/2026
**********************************************************************/
/*** Library ***/
#include "bno055.h"

#define BNO055_QUAT_SCALE (1.0f / 16384.0f) // 2^-14

/*** Procedure & Function Declaration ***/
static uint8_t BNO055_chip_id(bno055_par* par);
static void BNO055_set_mode(bno055_par* par, uint8_t op_mode);
static void BNO055_set_ext_crystal(bno055_par* par, uint8_t use_ext_32khz);
static void BNO055_read_fusion(bno055_par* par);
static void BNO055_read_raw_sensors(bno055_par* par);
static void BNO055_read_calib_status(bno055_par* par);
static uint8_t BNO055_is_fully_calibrated(bno055_par* par);
static void BNO055_get_calib_profile(bno055_par* par, uint8_t buf22[22]);
static void BNO055_set_calib_profile(bno055_par* par, const uint8_t buf22[22]);
static void BNO055_soft_reset(bno055_par* par);

/*** Shared V-Table ***/
static bno055_run run_setup = {
    .chip_id             = BNO055_chip_id,
    .set_mode            = BNO055_set_mode,
    .set_ext_crystal     = BNO055_set_ext_crystal,
    .read_fusion         = BNO055_read_fusion,
    .read_raw_sensors    = BNO055_read_raw_sensors,
    .read_calib_status   = BNO055_read_calib_status,
    .is_fully_calibrated = BNO055_is_fully_calibrated,
    .get_calib_profile   = BNO055_get_calib_profile,
    .set_calib_profile   = BNO055_set_calib_profile,
    .soft_reset          = BNO055_soft_reset
};

/*** Internal I2C Helpers ***/
static void BNO055_write_reg(TWI_Handler* bus, uint8_t addr, uint8_t reg, uint8_t val)
{
    bus->start();
    bus->connect(addr, TWI_WRITE);
    bus->master_write(reg);
    bus->master_write(val);
    bus->stop();
}

static uint8_t BNO055_read_reg(TWI_Handler* bus, uint8_t addr, uint8_t reg)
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

static void BNO055_read_burst(TWI_Handler* bus, uint8_t addr, uint8_t start_reg, uint8_t* dst, uint8_t len)
{
    bus->start();
    bus->connect(addr, TWI_WRITE);
    bus->master_write(start_reg);
    bus->start();
    bus->connect(addr, TWI_READ);
    for(uint8_t i = 0U; i < (len - 1U); i++){
        dst[i] = bus->master_read(TWI_ACK);
    }
    dst[len - 1U] = bus->master_read(TWI_NACK);
    bus->stop();
}

/*** Constructor ***/
BNO055_Handle bno055_enable(uint8_t i2c_addr, uint8_t op_mode)
{
    uint8_t addr = (i2c_addr == BNO055_I2C_ADDR_HIGH) ? BNO055_I2C_ADDR_HIGH : BNO055_I2C_ADDR_LOW;
    uint8_t mode = op_mode ? op_mode : BNO055_MODE_NDOF;
    TWI_Handler* bus = twi();

    BNO055_Handle setup = {
        .par = {
            .twi      = bus,
            .i2c_addr = addr,
            .chip_id  = 0x00U,
            .op_mode  = BNO055_MODE_CONFIG,
            .calib    = {0},
            .data     = {0}
        },
        .run = &run_setup
    };

    // Wait up to ~700 ms if BNO055 just powered on (POR boot takes ~650 ms)
    for(uint8_t tries = 0U; tries < 15U; tries++){
        setup.par.chip_id = BNO055_read_reg(bus, addr, BNO055_REG_CHIP_ID);
        if(setup.par.chip_id == BNO055_CHIP_ID_VAL) break;
        _delay_ms(50);
    }

    BNO055_set_mode(&setup.par, BNO055_MODE_CONFIG);
    BNO055_write_reg(bus, addr, BNO055_REG_PAGE_ID, 0x00U);
    BNO055_write_reg(bus, addr, BNO055_REG_PWR_MODE, BNO055_PWR_NORMAL);
    BNO055_write_reg(bus, addr, BNO055_REG_UNIT_SEL, 0x00U); // m/s^2, dps, degrees, °C
    BNO055_set_ext_crystal(&setup.par, 1U);
    BNO055_set_mode(&setup.par, mode);

    return setup;
}

/*** Procedure & Function Definition ***/
static uint8_t BNO055_chip_id(bno055_par* par)
{
    par->chip_id = BNO055_read_reg(par->twi, par->i2c_addr, BNO055_REG_CHIP_ID);
    return par->chip_id;
}

static void BNO055_set_mode(bno055_par* par, uint8_t op_mode)
{
    par->op_mode = (op_mode & 0x0FU);
    BNO055_write_reg(par->twi, par->i2c_addr, BNO055_REG_OPR_MODE, par->op_mode);
    if(par->op_mode == BNO055_MODE_CONFIG) _delay_ms(20);
    else                                   _delay_ms(10);
}

static void BNO055_set_ext_crystal(bno055_par* par, uint8_t use_ext_32khz)
{
    uint8_t prev_mode = par->op_mode;
    if(prev_mode != BNO055_MODE_CONFIG){
        BNO055_set_mode(par, BNO055_MODE_CONFIG);
    }

    BNO055_write_reg(par->twi, par->i2c_addr, BNO055_REG_PAGE_ID, 0x00U);
    BNO055_write_reg(par->twi, par->i2c_addr, BNO055_REG_SYS_TRIGGER, use_ext_32khz ? 0x80U : 0x00U);
    _delay_ms(10);

    if(prev_mode != BNO055_MODE_CONFIG){
        BNO055_set_mode(par, prev_mode);
    }
}

static void BNO055_read_fusion(bno055_par* par)
{
    uint8_t buf[28];

    // Burst read 28 bytes starting at EUL_HEADING_LSB (0x1A .. 0x35)
    // 0..5: Euler (H, R, P) | 6..13: Quat (W, X, Y, Z) | 14..19: LinAcc | 20..25: Grav | 26: Temp | 27: Calib
    BNO055_read_burst(par->twi, par->i2c_addr, BNO055_REG_EUL_HEADING_LSB, buf, 28U);

    int16_t eul_h = (int16_t)(((uint16_t)buf[1]  << 8) | buf[0]);
    int16_t eul_r = (int16_t)(((uint16_t)buf[3]  << 8) | buf[2]);
    int16_t eul_p = (int16_t)(((uint16_t)buf[5]  << 8) | buf[4]);

    par->data.heading_deg = (float)eul_h / 16.0f;
    par->data.roll_deg    = (float)eul_r / 16.0f;
    par->data.pitch_deg   = (float)eul_p / 16.0f;

    int16_t qw = (int16_t)(((uint16_t)buf[7]  << 8) | buf[6]);
    int16_t qx = (int16_t)(((uint16_t)buf[9]  << 8) | buf[8]);
    int16_t qy = (int16_t)(((uint16_t)buf[11] << 8) | buf[10]);
    int16_t qz = (int16_t)(((uint16_t)buf[13] << 8) | buf[12]);

    par->data.qw = (float)qw * BNO055_QUAT_SCALE;
    par->data.qx = (float)qx * BNO055_QUAT_SCALE;
    par->data.qy = (float)qy * BNO055_QUAT_SCALE;
    par->data.qz = (float)qz * BNO055_QUAT_SCALE;

    int16_t lx = (int16_t)(((uint16_t)buf[15] << 8) | buf[14]);
    int16_t ly = (int16_t)(((uint16_t)buf[17] << 8) | buf[16]);
    int16_t lz = (int16_t)(((uint16_t)buf[19] << 8) | buf[18]);

    par->data.lin_ax = (float)lx / 100.0f;
    par->data.lin_ay = (float)ly / 100.0f;
    par->data.lin_az = (float)lz / 100.0f;

    int16_t gx = (int16_t)(((uint16_t)buf[21] << 8) | buf[20]);
    int16_t gy = (int16_t)(((uint16_t)buf[23] << 8) | buf[22]);
    int16_t gz = (int16_t)(((uint16_t)buf[25] << 8) | buf[24]);

    par->data.grav_x = (float)gx / 100.0f;
    par->data.grav_y = (float)gy / 100.0f;
    par->data.grav_z = (float)gz / 100.0f;

    par->data.temp_c = (int8_t)buf[26];

    uint8_t cal = buf[27];
    par->calib.sys   = (uint8_t)((cal >> 6) & 0x03U);
    par->calib.gyro  = (uint8_t)((cal >> 4) & 0x03U);
    par->calib.accel = (uint8_t)((cal >> 2) & 0x03U);
    par->calib.mag   = (uint8_t)(cal & 0x03U);
}

static void BNO055_read_raw_sensors(bno055_par* par)
{
    uint8_t buf[18];

    // Burst read 18 bytes starting at ACC_DATA_X_LSB (0x08 .. 0x19)
    BNO055_read_burst(par->twi, par->i2c_addr, BNO055_REG_ACC_DATA_X_LSB, buf, 18U);

    int16_t ax = (int16_t)(((uint16_t)buf[1]  << 8) | buf[0]);
    int16_t ay = (int16_t)(((uint16_t)buf[3]  << 8) | buf[2]);
    int16_t az = (int16_t)(((uint16_t)buf[5]  << 8) | buf[4]);
    int16_t mx = (int16_t)(((uint16_t)buf[7]  << 8) | buf[6]);
    int16_t my = (int16_t)(((uint16_t)buf[9]  << 8) | buf[8]);
    int16_t mz = (int16_t)(((uint16_t)buf[11] << 8) | buf[10]);
    int16_t gx = (int16_t)(((uint16_t)buf[13] << 8) | buf[12]);
    int16_t gy = (int16_t)(((uint16_t)buf[15] << 8) | buf[14]);
    int16_t gz = (int16_t)(((uint16_t)buf[17] << 8) | buf[16]);

    par->data.ax_ms2 = (float)ax / 100.0f; // 1 m/s^2 = 100 LSB
    par->data.ay_ms2 = (float)ay / 100.0f;
    par->data.az_ms2 = (float)az / 100.0f;
    par->data.mx_ut  = (float)mx / 16.0f;  // 1 uT = 16 LSB
    par->data.my_ut  = (float)my / 16.0f;
    par->data.mz_ut  = (float)mz / 16.0f;
    par->data.gx_dps = (float)gx / 16.0f;  // 1 dps = 16 LSB
    par->data.gy_dps = (float)gy / 16.0f;
    par->data.gz_dps = (float)gz / 16.0f;
}

static void BNO055_read_calib_status(bno055_par* par)
{
    uint8_t cal = BNO055_read_reg(par->twi, par->i2c_addr, BNO055_REG_CALIB_STAT);
    par->calib.sys   = (uint8_t)((cal >> 6) & 0x03U);
    par->calib.gyro  = (uint8_t)((cal >> 4) & 0x03U);
    par->calib.accel = (uint8_t)((cal >> 2) & 0x03U);
    par->calib.mag   = (uint8_t)(cal & 0x03U);
}

static uint8_t BNO055_is_fully_calibrated(bno055_par* par)
{
    BNO055_read_calib_status(par);
    return (par->calib.sys == 3U && par->calib.gyro == 3U &&
            par->calib.accel == 3U && par->calib.mag == 3U) ? 1U : 0U;
}

static void BNO055_get_calib_profile(bno055_par* par, uint8_t buf22[22])
{
    if(!buf22) return;
    uint8_t prev_mode = par->op_mode;
    BNO055_set_mode(par, BNO055_MODE_CONFIG);
    BNO055_read_burst(par->twi, par->i2c_addr, BNO055_REG_CALIB_OFFSET, buf22, 22U);
    BNO055_set_mode(par, prev_mode);
}

static void BNO055_set_calib_profile(bno055_par* par, const uint8_t buf22[22])
{
    if(!buf22) return;
    uint8_t prev_mode = par->op_mode;
    BNO055_set_mode(par, BNO055_MODE_CONFIG);

    par->twi->start();
    par->twi->connect(par->i2c_addr, TWI_WRITE);
    par->twi->master_write(BNO055_REG_CALIB_OFFSET);
    for(uint8_t i = 0U; i < 22U; i++){
        par->twi->master_write(buf22[i]);
    }
    par->twi->stop();

    BNO055_set_mode(par, prev_mode);
}

static void BNO055_soft_reset(bno055_par* par)
{
    BNO055_write_reg(par->twi, par->i2c_addr, BNO055_REG_SYS_TRIGGER, 0x20U);
    _delay_ms(650); // BNO055 POR reset duration
    BNO055_set_mode(par, par->op_mode);
}

/*** EOF ***/

