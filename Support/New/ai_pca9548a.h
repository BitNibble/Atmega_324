/**********************************************************************
    PCA9548A / TCA9548A (8-Channel I2C Bus Switch & Multiplexer)
Author:   <sergio.salazar.santos@gmail.com>
License:  GNU General Public License
Hardware: Atmega324A (TWI / I2C)
Date:     10/12/2026
**********************************************************************/
#ifndef _PCA9548A_H_
	#define _PCA9548A_H_

/*** Library ***/
#include "atmega324a.h"
#include "atmega324a_twi.h"

/*** Constant & Macro ***/
// 7-bit I2C Address Range: 0x70 .. 0x77 (A2, A1, A0 pins)
#define PCA9548A_I2C_ADDR_DEFAULT 0x70

// Channel Bitmasks
#define PCA9548A_CH_NONE 0x00U
#define PCA9548A_CH0     (1U << 0)
#define PCA9548A_CH1     (1U << 1)
#define PCA9548A_CH2     (1U << 2)
#define PCA9548A_CH3     (1U << 3)
#define PCA9548A_CH4     (1U << 4)
#define PCA9548A_CH5     (1U << 5)
#define PCA9548A_CH6     (1U << 6)
#define PCA9548A_CH7     (1U << 7)

/*** Parameters (Per-Instance State) ***/
typedef struct {
    TWI_Handler* twi;
    uint8_t i2c_addr;       // 7-bit slave address (0x70..0x77)
    uint8_t channel_mask;   // Active 8-bit channel mask (0x00 = all disconnected)
} pca9548a_par;

/*** V-Table (Shared in Flash) ***/
typedef const struct {
    void (*select_channel)(pca9548a_par* par, uint8_t ch);       // Enable single channel 0..7 (disconnects others)
    void (*set_mask)(pca9548a_par* par, uint8_t mask);           // Enable any combination of channels via bitmask
    void (*enable_channel)(pca9548a_par* par, uint8_t ch);       // Add channel 0..7 to active mask
    void (*disable_channel)(pca9548a_par* par, uint8_t ch);      // Remove channel 0..7 from active mask
    void (*disable_all)(pca9548a_par* par);                      // Disconnect all 8 downstream I2C buses
    uint8_t (*read_mask)(pca9548a_par* par);                     // Read live control register back from chip
    uint8_t (*probe_device)(pca9548a_par* par, uint8_t ch, uint8_t target_addr); // Check if slave ACKs on ch
} pca9548a_run;

/*** Multi-Instance Handle ***/
typedef struct {
    pca9548a_par par;
    pca9548a_run* run;
} PCA9548A_Handle;

PCA9548A_Handle pca9548a_enable(uint8_t i2c_addr);

#endif
/*** EOF ***/

