/**********************************************************************
    VL53L0X (Time-of-Flight Laser Ranging I2C Sensor, 30mm..2000mm)
Author:   <sergio.salazar.santos@gmail.com>
License:  GNU General Public License
Hardware: Atmega324A (TWI / I2C)
Date:     10/12/2026
**********************************************************************/
#ifndef _VL53L0X_H_
	#define _VL53L0X_H_

/*** Library ***/
#include "atmega324a.h"
#include "atmega324a_twi.h"

/*** Constant & Macro ***/
#define VL53L0X_I2C_ADDR_DEFAULT          0x29 // Factory default 7-bit I2C address

// Key Register Map
#define VL53L0X_REG_SYSRANGE_START        0x00
#define VL53L0X_REG_SYSTEM_SEQUENCE_CFG   0x01
#define VL53L0X_REG_SYSTEM_INTERMEAS_MS   0x04
#define VL53L0X_REG_SYSTEM_INT_CFG_GPIO   0x0A
#define VL53L0X_REG_GPIO_HV_MUX_ACTIVE_HI 0x84
#define VL53L0X_REG_SYSTEM_INT_CLEAR      0x0B
#define VL53L0X_REG_RESULT_INT_STATUS     0x13
#define VL53L0X_REG_RESULT_RANGE_STATUS   0x14 // 12-byte result frame (range at +10..+11)
#define VL53L0X_REG_FINAL_RANGE_MIN_RATE  0x44
#define VL53L0X_REG_PRE_RANGE_VCSEL_PRD   0x50
#define VL53L0X_REG_FINAL_RANGE_VCSEL_PRD 0x70
#define VL53L0X_REG_I2C_SLAVE_ADDR        0x8A
#define VL53L0X_REG_VHV_CONFIG_PAD_SCL    0x89
#define VL53L0X_REG_IDENTIFICATION_MODEL  0xC0 // Returns 0xEE

// Error / Out-of-Range Sentinel
#define VL53L0X_OUT_OF_RANGE              8190U

/*** Parameters (Per-Instance State) ***/
typedef struct {
    TWI_Handler* twi;
    uint8_t i2c_addr;          // Current 7-bit I2C address (default 0x29)
    uint8_t model_id;          // Should read 0xEE
    uint8_t stop_variable;     // Internal ST factory stop variable
    uint8_t continuous_active; // 1 when continuous ranging is running
    uint16_t distance_mm;      // Latest distance in millimeters
    float distance_cm;         // Latest distance in centimeters
    uint8_t range_status;      // Raw hardware range status nibble (11 = valid)
    uint8_t range_valid;       // 1 if target lock is valid, 0 if out-of-range/timeout
} vl53l0x_par;

/*** V-Table (Shared in Flash) ***/
typedef const struct {
    uint8_t (*model_id)(vl53l0x_par* par);
    void (*set_address)(vl53l0x_par* par, uint8_t new_addr_7bit);
    void (*set_long_range)(vl53l0x_par* par, uint8_t enable);
    uint16_t (*read_single_mm)(vl53l0x_par* par);
    void (*start_continuous)(vl53l0x_par* par, uint32_t period_ms);
    void (*stop_continuous)(vl53l0x_par* par);
    uint8_t (*data_ready)(vl53l0x_par* par);
    uint16_t (*read_continuous_mm)(vl53l0x_par* par);
} vl53l0x_run;

/*** Multi-Instance Handle ***/
typedef struct {
    vl53l0x_par par;
    vl53l0x_run* run;
} VL53L0X_Handle;

VL53L0X_Handle vl53l0x_enable(uint8_t i2c_addr, uint8_t use_2v8_io);

#endif
/*** EOF ***/

