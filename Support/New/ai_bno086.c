/**********************************************************************
    BNO086 (9-DOF VR IMU Sensor Fusion via SHTP over I2C)
Author:   <sergio.salazar.santos@gmail.com>
License:  GNU General Public License
Hardware: Atmega324A (TWI / I2C)
Date:     10/12/2026
**********************************************************************/
/*** Library ***/
#include "bno086.h"

#ifndef M_PI
	#define M_PI 3.14159265358979323846f
#endif

// Fixed-Point Q-Format Scale Multipliers (1 / 2^Q)
#define Q4_SCALE   0.0625f        // 2^-4
#define Q8_SCALE   0.00390625f    // 2^-8
#define Q9_SCALE   0.001953125f   // 2^-9
#define Q12_SCALE  0.0002441406f  // 2^-12
#define Q14_SCALE  0.00006103516f // 2^-14

/*** Procedure & Function Declaration ***/
static void BNO086_soft_reset(bno086_par* par);
static void BNO086_enable_report(bno086_par* par, uint8_t report_id, uint16_t interval_ms);
static void BNO086_disable_report(bno086_par* par, uint8_t report_id);
static uint8_t BNO086_poll(bno086_par* par);
static void BNO086_tare_now(bno086_par* par);

/*** Shared V-Table ***/
static bno086_run run_setup = {
    .soft_reset     = BNO086_soft_reset,
    .enable_report  = BNO086_enable_report,
    .disable_report = BNO086_disable_report,
    .poll           = BNO086_poll,
    .tare_now       = BNO086_tare_now
};

/*** Internal SHTP Packet Helpers ***/
static void BNO086_send_packet(bno086_par* par, uint8_t channel, const uint8_t* payload, uint8_t payload_len)
{
    uint16_t total_len = (uint16_t)payload_len + 4U;

    par->twi->start();
    par->twi->connect(par->i2c_addr, TWI_WRITE);
    par->twi->master_write((uint8_t)(total_len & 0xFFU));
    par->twi->master_write((uint8_t)(total_len >> 8));
    par->twi->master_write(channel);
    par->twi->master_write(par->seq_num[channel]++);

    for(uint8_t i = 0U; i < payload_len; i++){
        par->twi->master_write(payload[i]);
    }
    par->twi->stop();
}

static uint16_t BNO086_read_packet(bno086_par* par)
{
    // 1. Read 4-byte SHTP header first to determine exact payload length
    par->twi->start();
    par->twi->connect(par->i2c_addr, TWI_READ);
    uint8_t len_l   = par->twi->master_read(TWI_ACK);
    uint8_t len_h   = par->twi->master_read(TWI_ACK);
    uint8_t channel = par->twi->master_read(TWI_ACK);
    uint8_t seq     = par->twi->master_read(TWI_NACK);
    par->twi->stop();

    (void)seq;
    uint16_t total_len = (((uint16_t)len_h & 0x7FU) << 8) | len_l;
    if(total_len <= 4U || total_len == 0x7FFFU){
        return 0U; // No packet waiting on sensor hub
    }

    uint16_t read_len = total_len;
    if(read_len > sizeof(par->packet_buf)){
        read_len = sizeof(par->packet_buf);
    }

    // 2. Read full SHTP frame (header + payload) in a single I2C read transaction
    par->twi->start();
    par->twi->connect(par->i2c_addr, TWI_READ);
    for(uint16_t i = 0U; i < (read_len - 1U); i++){
        par->packet_buf[i] = par->twi->master_read(TWI_ACK);
    }
    par->packet_buf[read_len - 1U] = par->twi->master_read(TWI_NACK);
    par->twi->stop();

    par->packet_buf[2] = channel;
    return read_len;
}

static void BNO086_quat_to_euler(bno086_par* par)
{
    float qi = par->data.qi;
    float qj = par->data.qj;
    float qk = par->data.qk;
    float qr = par->data.qreal;

    float sqr = qr * qr;
    float sqi = qi * qi;
    float sqj = qj * qj;
    float sqk = qk * qk;

    float sinp = 2.0f * ((qr * qj) - (qk * qi));
    if(sinp >  1.0f) sinp =  1.0f;
    if(sinp < -1.0f) sinp = -1.0f;

    par->data.roll_deg  = atan2f(2.0f * ((qr * qi) + (qj * qk)), (sqr - sqi - sqj + sqk)) * (180.0f / (float)M_PI);
    par->data.pitch_deg = asinf(sinp) * (180.0f / (float)M_PI);
    par->data.yaw_deg   = atan2f(2.0f * ((qr * qk) + (qi * qj)), (sqr + sqi - sqj - sqk)) * (180.0f / (float)M_PI);
}

static uint8_t BNO086_parse_input_report(bno086_par* par, uint16_t pkt_len)
{
    // Payload starts at offset 4; offset 4..8 is 5-byte Base Timestamp (0xFB + 4 bytes)
    uint16_t idx = 4U;
    if(pkt_len >= 9U && par->packet_buf[idx] == BNO086_SH2_BASE_TIMESTAMP){
        idx += 5U;
    }
    if((idx + 4U) > pkt_len) return 0U;

    uint8_t report_id = par->packet_buf[idx];
    uint8_t status    = (uint8_t)(par->packet_buf[idx + 2U] & 0x03U);
    par->data.accuracy       = status;
    par->data.last_report_id = report_id;

    int16_t d1 = (int16_t)(((uint16_t)par->packet_buf[idx + 5U] << 8) | par->packet_buf[idx + 4U]);
    int16_t d2 = (int16_t)(((uint16_t)par->packet_buf[idx + 7U] << 8) | par->packet_buf[idx + 6U]);
    int16_t d3 = (int16_t)(((uint16_t)par->packet_buf[idx + 9U] << 8) | par->packet_buf[idx + 8U]);

    switch(report_id){
        case BNO086_REPORT_ROTATION_VEC:
        case BNO086_REPORT_GAME_ROT_VEC:
            if((idx + 12U) <= pkt_len){
                int16_t d4 = (int16_t)(((uint16_t)par->packet_buf[idx + 11U] << 8) | par->packet_buf[idx + 10U]);
                par->data.qi    = (float)d1 * Q14_SCALE;
                par->data.qj    = (float)d2 * Q14_SCALE;
                par->data.qk    = (float)d3 * Q14_SCALE;
                par->data.qreal = (float)d4 * Q14_SCALE;
                if((idx + 14U) <= pkt_len){
                    int16_t acc = (int16_t)(((uint16_t)par->packet_buf[idx + 13U] << 8) | par->packet_buf[idx + 12U]);
                    par->data.quat_accuracy_rad = (float)acc * Q12_SCALE;
                }
                BNO086_quat_to_euler(par);
            }
            break;

        case BNO086_REPORT_ACCELEROMETER:
            par->data.ax_ms2 = (float)d1 * Q8_SCALE;
            par->data.ay_ms2 = (float)d2 * Q8_SCALE;
            par->data.az_ms2 = (float)d3 * Q8_SCALE;
            break;

        case BNO086_REPORT_LINEAR_ACCEL:
            par->data.lin_ax = (float)d1 * Q8_SCALE;
            par->data.lin_ay = (float)d2 * Q8_SCALE;
            par->data.lin_az = (float)d3 * Q8_SCALE;
            break;

        case BNO086_REPORT_GYROSCOPE:
            par->data.gx_rads = (float)d1 * Q9_SCALE;
            par->data.gy_rads = (float)d2 * Q9_SCALE;
            par->data.gz_rads = (float)d3 * Q9_SCALE;
            break;

        case BNO086_REPORT_MAGNETOMETER:
            par->data.mx_ut = (float)d1 * Q4_SCALE;
            par->data.my_ut = (float)d2 * Q4_SCALE;
            par->data.mz_ut = (float)d3 * Q4_SCALE;
            break;

        default:
            break;
    }

    return report_id;
}

/*** Constructor ***/
BNO086_Handle bno086_enable(uint8_t i2c_addr)
{
    uint8_t addr = (i2c_addr == BNO086_I2C_ADDR_ALT) ? BNO086_I2C_ADDR_ALT : BNO086_I2C_ADDR_DEFAULT;

    BNO086_Handle setup = {
        .par = {
            .twi        = twi(),
            .i2c_addr   = addr,
            .seq_num    = {0},
            .packet_buf = {0},
            .data       = {0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0U, 0U}
        },
        .run = &run_setup
    };

    BNO086_soft_reset(&setup.par);

    // Flush startup advertisement & reset complete packets
    for(uint8_t i = 0U; i < 4U; i++){
        (void)BNO086_read_packet(&setup.par);
        _delay_ms(10);
    }

    return setup;
}

/*** Procedure & Function Definition ***/
static void BNO086_soft_reset(bno086_par* par)
{
    uint8_t reset_cmd[1] = { 0x01U }; // Executable channel: 1 = Reset
    BNO086_send_packet(par, BNO086_CH_EXECUTABLE, reset_cmd, 1U);
    _delay_ms(100);
}

static void BNO086_enable_report(bno086_par* par, uint8_t report_id, uint16_t interval_ms)
{
    uint32_t interval_us = (uint32_t)interval_ms * 1000UL;
    uint8_t cmd[17] = {0};

    cmd[0] = BNO086_SH2_SET_FEATURE_CMD;
    cmd[1] = report_id;
    cmd[5] = (uint8_t)(interval_us & 0xFFUL);
    cmd[6] = (uint8_t)((interval_us >> 8)  & 0xFFUL);
    cmd[7] = (uint8_t)((interval_us >> 16) & 0xFFUL);
    cmd[8] = (uint8_t)((interval_us >> 24) & 0xFFUL);

    BNO086_send_packet(par, BNO086_CH_CONTROL, cmd, 17U);
}

static void BNO086_disable_report(bno086_par* par, uint8_t report_id)
{
    uint8_t cmd[17] = {0};
    cmd[0] = BNO086_SH2_SET_FEATURE_CMD;
    cmd[1] = report_id;
    BNO086_send_packet(par, BNO086_CH_CONTROL, cmd, 17U);
}

static uint8_t BNO086_poll(bno086_par* par)
{
    uint16_t pkt_len = BNO086_read_packet(par);
    if(pkt_len == 0U) return 0U;

    uint8_t channel = par->packet_buf[2];
    if(channel == BNO086_CH_REPORTS || channel == BNO086_CH_WAKE_REPORTS){
        return BNO086_parse_input_report(par, pkt_len);
    }

    return 0U;
}

static void BNO086_tare_now(bno086_par* par)
{
    uint8_t cmd[12] = {0};
    cmd[0] = BNO086_SH2_COMMAND_REQ;
    cmd[1] = par->seq_num[BNO086_CH_CONTROL];
    cmd[2] = BNO086_CMD_TARE;
    cmd[3] = 0x00U; // Sub-command: Tare Now
    cmd[4] = 0x07U; // Axes mask: X (1) | Y (2) | Z (4) = all 3 axes
    cmd[5] = 0x00U; // Basis: Rotation Vector (0x00)

    BNO086_send_packet(par, BNO086_CH_CONTROL, cmd, 12U);
}

/*** EOF ***/

