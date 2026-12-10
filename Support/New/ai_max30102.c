/**********************************************************************
    MAX30102 (Pulse Oximeter & Heart-Rate PPG I2C Sensor)
Author:   <sergio.salazar.santos@gmail.com>
License:  GNU General Public License
Hardware: Atmega324A (TWI / I2C)
Date:     10/12/2026
**********************************************************************/
/*** Library ***/
#include "max30102.h"
#include <math.h>

#define MAX30102_FINGER_THRESHOLD 50000UL // IR counts above this indicate finger contact
#define MAX30102_SAMPLE_PERIOD_MS 40.0f   // 100 Hz ADC / 4x FIFO averaging = 25 Hz (40 ms/sample)

/*** Procedure & Function Declaration ***/
static uint8_t MAX30102_part_id(max30102_par* par);
static void MAX30102_set_led_current(max30102_par* par, uint8_t red_ma, uint8_t ir_ma);
static uint8_t MAX30102_available(max30102_par* par);
static uint8_t MAX30102_read_fifo_sample(max30102_par* par);
static uint8_t MAX30102_update(max30102_par* par);
static float MAX30102_read_temperature(max30102_par* par);
static void MAX30102_shutdown(max30102_par* par, uint8_t sleep);
static void MAX30102_reset(max30102_par* par);

/*** Shared V-Table ***/
static max30102_run run_setup = {
    .part_id          = MAX30102_part_id,
    .set_led_current  = MAX30102_set_led_current,
    .available        = MAX30102_available,
    .read_fifo_sample = MAX30102_read_fifo_sample,
    .update           = MAX30102_update,
    .read_temperature = MAX30102_read_temperature,
    .shutdown         = MAX30102_shutdown,
    .reset            = MAX30102_reset
};

/*** Internal I2C Helpers ***/
static void MAX30102_write_reg(TWI_Handler* bus, uint8_t addr, uint8_t reg, uint8_t val)
{
    bus->start();
    bus->connect(addr, TWI_WRITE);
    bus->master_write(reg);
    bus->master_write(val);
    bus->stop();
}

static uint8_t MAX30102_read_reg(TWI_Handler* bus, uint8_t addr, uint8_t reg)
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
MAX30102_Handle max30102_enable(uint8_t red_ma, uint8_t ir_ma)
{
    TWI_Handler* bus = twi();

    MAX30102_Handle setup = {
        .par = {
            .twi            = bus,
            .i2c_addr       = MAX30102_I2C_ADDR,
            .part_id        = 0x00U,
            .raw_red        = 0UL,
            .raw_ir         = 0UL,
            .dc_red         = 0.0f,
            .dc_ir          = 0.0f,
            .ac_red_sq_sum  = 0.0f,
            .ac_ir_sq_sum   = 0.0f,
            .rms_samples    = 0U,
            .prev_ac_ir     = 0.0f,
            .rising_edge    = 0U,
            .sample_tick    = 0UL,
            .last_beat_tick = 0UL,
            .bpm_hist       = {0.0f, 0.0f, 0.0f, 0.0f},
            .bpm_idx        = 0U,
            .finger_present = 0U,
            .bpm            = 0.0f,
            .spo2_percent   = 0.0f,
            .temp_c         = 25.0f
        },
        .run = &run_setup
    };

    MAX30102_reset(&setup.par);
    setup.par.part_id = MAX30102_read_reg(bus, MAX30102_I2C_ADDR, MAX30102_REG_PART_ID);

    // Clear FIFO pointers
    MAX30102_write_reg(bus, MAX30102_I2C_ADDR, MAX30102_REG_FIFO_WR_PTR, 0x00U);
    MAX30102_write_reg(bus, MAX30102_I2C_ADDR, MAX30102_REG_OVF_COUNTER, 0x00U);
    MAX30102_write_reg(bus, MAX30102_I2C_ADDR, MAX30102_REG_FIFO_RD_PTR, 0x00U);

    // FIFO Config: SMP_AVE = 4 (010 << 5 = 0x40), FIFO_ROLLOVER_EN = 1 (0x10), A_FULL = 0x0F -> 0x5F
    MAX30102_write_reg(bus, MAX30102_I2C_ADDR, MAX30102_REG_FIFO_CONFIG, 0x5FU);

    // SpO2 Config: ADC_RGE = 4096 nA (01 << 5 = 0x20), SR = 100 Hz (001 << 2 = 0x04), LED_PW = 411 us / 18-bit (11 = 0x03) -> 0x27
    MAX30102_write_reg(bus, MAX30102_I2C_ADDR, MAX30102_REG_SPO2_CONFIG, 0x27U);

    // Set Red & IR LED Currents (default ~7 mA if 0 passed)
    MAX30102_set_led_current(&setup.par, red_ma ? red_ma : 7U, ir_ma ? ir_ma : 7U);

    // Enable SpO2 Mode (Red + IR)
    MAX30102_write_reg(bus, MAX30102_I2C_ADDR, MAX30102_REG_MODE_CONFIG, MAX30102_MODE_SPO2);

    return setup;
}

/*** Procedure & Function Definition ***/
static uint8_t MAX30102_part_id(max30102_par* par)
{
    par->part_id = MAX30102_read_reg(par->twi, par->i2c_addr, MAX30102_REG_PART_ID);
    return par->part_id;
}

static void MAX30102_set_led_current(max30102_par* par, uint8_t red_ma, uint8_t ir_ma)
{
    // 0.2 mA per LSB -> multiply mA by 5 (max 51 mA = 0xFF)
    uint16_t r_reg = (uint16_t)red_ma * 5U;
    uint16_t i_reg = (uint16_t)ir_ma  * 5U;
    if(r_reg > 255U) r_reg = 255U;
    if(i_reg > 255U) i_reg = 255U;

    MAX30102_write_reg(par->twi, par->i2c_addr, MAX30102_REG_LED1_PA, (uint8_t)r_reg);
    MAX30102_write_reg(par->twi, par->i2c_addr, MAX30102_REG_LED2_PA, (uint8_t)i_reg);
}

static uint8_t MAX30102_available(max30102_par* par)
{
    uint8_t wr = MAX30102_read_reg(par->twi, par->i2c_addr, MAX30102_REG_FIFO_WR_PTR) & 0x1FU;
    uint8_t rd = MAX30102_read_reg(par->twi, par->i2c_addr, MAX30102_REG_FIFO_RD_PTR) & 0x1FU;
    return (uint8_t)((wr - rd) & 0x1FU);
}

static uint8_t MAX30102_read_fifo_sample(max30102_par* par)
{
    uint8_t buf[6];

    par->twi->start();
    par->twi->connect(par->i2c_addr, TWI_WRITE);
    par->twi->master_write(MAX30102_REG_FIFO_DATA);
    par->twi->start();
    par->twi->connect(par->i2c_addr, TWI_READ);

    for(uint8_t i = 0U; i < 5U; i++){
        buf[i] = par->twi->master_read(TWI_ACK);
    }
    buf[5] = par->twi->master_read(TWI_NACK);
    par->twi->stop();

    par->raw_red = (((uint32_t)buf[0] << 16) | ((uint32_t)buf[1] << 8) | buf[2]) & 0x0003FFFFUL;
    par->raw_ir  = (((uint32_t)buf[3] << 16) | ((uint32_t)buf[4] << 8) | buf[5]) & 0x0003FFFFUL;

    return 1U;
}

static void MAX30102_process_sample(max30102_par* par)
{
    par->sample_tick++;

    if(par->raw_ir < MAX30102_FINGER_THRESHOLD){
        par->finger_present = 0U;
        par->dc_red         = (float)par->raw_red;
        par->dc_ir          = (float)par->raw_ir;
        par->ac_red_sq_sum  = 0.0f;
        par->ac_ir_sq_sum   = 0.0f;
        par->rms_samples    = 0U;
        par->bpm            = 0.0f;
        par->spo2_percent   = 0.0f;
        return;
    }

    if(!par->finger_present){
        // Finger just placed: seed DC baseline immediately
        par->finger_present = 1U;
        par->dc_red         = (float)par->raw_red;
        par->dc_ir          = (float)par->raw_ir;
        par->prev_ac_ir     = 0.0f;
        par->last_beat_tick = par->sample_tick;
    }

    // IIR DC Blocker (alpha = 0.95) extracts pulsatile AC component
    par->dc_red = (0.95f * par->dc_red) + (0.05f * (float)par->raw_red);
    par->dc_ir  = (0.95f * par->dc_ir)  + (0.05f * (float)par->raw_ir);

    float ac_red = (float)par->raw_red - par->dc_red;
    float ac_ir  = (float)par->raw_ir  - par->dc_ir;

    par->ac_red_sq_sum += (ac_red * ac_red);
    par->ac_ir_sq_sum  += (ac_ir  * ac_ir);
    par->rms_samples++;

    // Systolic Peak Detector on IR AC waveform
    if(ac_ir > par->prev_ac_ir && ac_ir > 40.0f){
        par->rising_edge = 1U;
    } else if(par->rising_edge && ac_ir < par->prev_ac_ir){
        par->rising_edge = 0U;
        uint32_t dt_ticks = par->sample_tick - par->last_beat_tick;
        float dt_ms = (float)dt_ticks * MAX30102_SAMPLE_PERIOD_MS;

        // Valid physiological beat interval: 300 ms (200 BPM) .. 2000 ms (30 BPM)
        if(dt_ms >= 300.0f && dt_ms <= 2000.0f){
            float inst_bpm = 60000.0f / dt_ms;
            par->bpm_hist[par->bpm_idx] = inst_bpm;
            par->bpm_idx = (uint8_t)((par->bpm_idx + 1U) & 0x03U);

            float sum_bpm = 0.0f;
            uint8_t count = 0U;
            for(uint8_t i = 0U; i < 4U; i++){
                if(par->bpm_hist[i] > 0.0f){
                    sum_bpm += par->bpm_hist[i];
                    count++;
                }
            }
            if(count > 0U) par->bpm = sum_bpm / (float)count;

            // Compute SpO2 from AC/DC Ratio-of-Ratios over the completed cardiac cycle
            if(par->rms_samples > 4U && par->dc_red > 1.0f && par->dc_ir > 1.0f && par->ac_ir_sq_sum > 1.0f){
                float rms_red = sqrtf(par->ac_red_sq_sum / (float)par->rms_samples);
                float rms_ir  = sqrtf(par->ac_ir_sq_sum  / (float)par->rms_samples);
                float ratio   = (rms_red / par->dc_red) / (rms_ir / par->dc_ir);
                float spo2    = (-45.060f * ratio * ratio) + (30.354f * ratio) + 94.845f;

                if(spo2 > 100.0f) spo2 = 100.0f;
                if(spo2 < 70.0f)  spo2 = 70.0f;
                par->spo2_percent = spo2;
            }

            par->ac_red_sq_sum = 0.0f;
            par->ac_ir_sq_sum  = 0.0f;
            par->rms_samples   = 0U;
        }
        par->last_beat_tick = par->sample_tick;
    }

    par->prev_ac_ir = ac_ir;
}

static uint8_t MAX30102_update(max30102_par* par)
{
    uint8_t n = MAX30102_available(par);
    for(uint8_t i = 0U; i < n; i++){
        (void)MAX30102_read_fifo_sample(par);
        MAX30102_process_sample(par);
    }
    return n;
}

static float MAX30102_read_temperature(max30102_par* par)
{
    MAX30102_write_reg(par->twi, par->i2c_addr, MAX30102_REG_TEMP_CONFIG, 0x01U);
    _delay_ms(30); // Temperature conversion takes ~29 ms

    int8_t t_int   = (int8_t)MAX30102_read_reg(par->twi, par->i2c_addr, MAX30102_REG_TEMP_INT);
    uint8_t t_frac = MAX30102_read_reg(par->twi, par->i2c_addr, MAX30102_REG_TEMP_FRAC) & 0x0FU;

    par->temp_c = (float)t_int + ((float)t_frac * 0.0625f);
    return par->temp_c;
}

static void MAX30102_shutdown(max30102_par* par, uint8_t sleep)
{
    uint8_t mode = MAX30102_read_reg(par->twi, par->i2c_addr, MAX30102_REG_MODE_CONFIG);
    if(sleep) mode |=  (1U << 7);
    else      mode &= ~(1U << 7);
    MAX30102_write_reg(par->twi, par->i2c_addr, MAX30102_REG_MODE_CONFIG, mode);
}

static void MAX30102_reset(max30102_par* par)
{
MAX30102_write_reg(par->twi, par->i2c_addr, MAX30102_REG_MODE_CONFIG, (1U << 6));
_delay_ms(10);
}
/*** EOF ***/

