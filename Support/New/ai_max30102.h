/**********************************************************************
    MAX30102 (Pulse Oximeter & Heart-Rate PPG I2C Sensor)
Author:   <sergio.salazar.santos@gmail.com>
License:  GNU General Public License
Hardware: Atmega324A (TWI / I2C)
Date:     10/12/2026
**********************************************************************/
#ifndef _MAX30102_H_
	#define _MAX30102_H_

/*** Library ***/
#include "atmega324a.h"
#include "atmega324a_twi.h"

/*** Constant & Macro ***/
#define MAX30102_I2C_ADDR           0x57 // Fixed 7-bit I2C slave address
#define MAX30102_PART_ID_VAL        0x15

// Interrupt & FIFO Registers
#define MAX30102_REG_INT_STATUS_1   0x00
#define MAX30102_REG_INT_STATUS_2   0x01
#define MAX30102_REG_INT_ENABLE_1   0x02
#define MAX30102_REG_INT_ENABLE_2   0x03
#define MAX30102_REG_FIFO_WR_PTR    0x04
#define MAX30102_REG_OVF_COUNTER    0x05
#define MAX30102_REG_FIFO_RD_PTR    0x06
#define MAX30102_REG_FIFO_DATA      0x07

// Configuration Registers
#define MAX30102_REG_FIFO_CONFIG    0x08
#define MAX30102_REG_MODE_CONFIG    0x09
#define MAX30102_REG_SPO2_CONFIG    0x0A
#define MAX30102_REG_LED1_PA        0x0C // Red LED pulse amplitude (0x00..0xFF -> 0..51 mA)
#define MAX30102_REG_LED2_PA        0x0D // IR LED pulse amplitude (0x00..0xFF -> 0..51 mA)
#define MAX30102_REG_MULTI_LED_1    0x11
#define MAX30102_REG_MULTI_LED_2    0x12

// Die Temperature & ID Registers
#define MAX30102_REG_TEMP_INT       0x1F
#define MAX30102_REG_TEMP_FRAC      0x20
#define MAX30102_REG_TEMP_CONFIG    0x21
#define MAX30102_REG_REV_ID         0xFE
#define MAX30102_REG_PART_ID        0xFF // Fixed Part ID = 0x15

// Operating Modes (MODE_CONFIG[2:0])
#define MAX30102_MODE_HEART_RATE    0x02 // Red LED only
#define MAX30102_MODE_SPO2          0x03 // Red + IR LEDs (Default)
#define MAX30102_MODE_MULTI_LED     0x07

/*** Parameters (Per-Instance State) ***/
typedef struct {
    TWI_Handler* twi;
    uint8_t i2c_addr;
    uint8_t part_id;

    // Latest 18-bit Raw FIFO Optical Counts (0..262143)
    uint32_t raw_red;
    uint32_t raw_ir;

    // Internal DC-Blocker & Beat/SpO2 Signal Processing State
    float dc_red;
    float dc_ir;
    float ac_red_sq_sum;
    float ac_ir_sq_sum;
    uint16_t rms_samples;
    float prev_ac_ir;
    uint8_t rising_edge;
    uint32_t sample_tick;        // Sample counter (40 ms per sample @ 25 Hz effective)
    uint32_t last_beat_tick;
    float bpm_hist[4];
    uint8_t bpm_idx;

    // Processed Vital-Sign Outputs
    uint8_t finger_present;      // 1 if finger detected on optical window
    float bpm;                   // Smoothed Heart Rate in Beats Per Minute (30..200)
    float spo2_percent;          // Estimated Blood Oxygen Saturation (70.0..100.0 %)
    float temp_c;                // Die temperature in °C
} max30102_par;

/*** V-Table (Shared in Flash) ***/
typedef const struct {
    uint8_t (*part_id)(max30102_par* par);
    void (*set_led_current)(max30102_par* par, uint8_t red_ma, uint8_t ir_ma);
    uint8_t (*available)(max30102_par* par);         // Number of unread 6-byte samples in FIFO
    uint8_t (*read_fifo_sample)(max30102_par* par);  // Pop 1 Red+IR sample into raw_red & raw_ir
    uint8_t (*update)(max30102_par* par);            // Drain FIFO, update finger_present, bpm & spo2_percent
    float (*read_temperature)(max30102_par* par);
    void (*shutdown)(max30102_par* par, uint8_t sleep);
    void (*reset)(max30102_par* par);
} max30102_run;

/*** Multi-Instance Handle ***/
typedef struct {
    max30102_par par;
    max30102_run* run;
} MAX30102_Handle;

MAX30102_Handle max30102_enable(uint8_t red_ma, uint8_t ir_ma);

#endif
/*** EOF ***/

