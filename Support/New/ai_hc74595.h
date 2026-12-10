/**********************************************************************
    74HC595 (Cascaded 8-Bit Serial-In / Parallel-Out Shift Register)
Author:   <sergio.salazar.santos@gmail.com>
License:  GNU General Public License
Hardware: Atmega324A
Date:     10/12/2026
**********************************************************************/
#ifndef _HC74595_H_
	#define _HC74595_H_

/*** Library ***/
#include "atmega324a.h"

/*** Constant & Macro ***/
#define HC595_MAX_CHIPS   8U  // Supports up to 8 daisy-chained 74HC595s (64 outputs)
#define HC595_MSB_FIRST   0U
#define HC595_LSB_FIRST   1U
#define HC595_PIN_UNUSED  0xFF

/*** Parameters (Per-Instance State) ***/
typedef struct {
    Atmega324A_GpioRegister* gpio;
    uint8_t ds_mask;          // SER / DS (Serial Data Input, pin 14)
    uint8_t shcp_mask;        // SRCLK / SHCP (Shift Register Clock, pin 11)
    uint8_t stcp_mask;        // RCLK / STCP (Storage Latch Clock, pin 12)
    uint8_t oe_mask;          // OE (Active-Low Output Enable, pin 13, 0 = unused)
    uint8_t mr_mask;          // SRCLR / MR (Active-Low Master Reset, pin 10, 0 = unused)

    uint8_t num_chips;        // Number of cascaded 74HC595 ICs (1..8)
    uint8_t bit_order;        // HC595_MSB_FIRST or HC595_LSB_FIRST
    uint8_t auto_latch;       // 1 = automatically pulse STCP on every write/bit change
    uint8_t state[HC595_MAX_CHIPS]; // Shadow output buffer (chip[0] = nearest MCU)
} hc74595_par;

/*** V-Table (Shared in Flash) ***/
typedef const struct {
    void (*latch)(hc74595_par* par);                                     // Pulse STCP to update outputs
    void (*flush)(hc74595_par* par);                                     // Shift out entire shadow buffer & latch
    void (*write_byte)(hc74595_par* par, uint8_t data);                  // Single-chip 8-bit write
    void (*write_word)(hc74595_par* par, uint16_t data);                 // 2-chip 16-bit write
    void (*write_chain)(hc74595_par* par, const uint8_t* data, uint8_t len); // N-chip array write
    void (*set_bit)(hc74595_par* par, uint8_t pin_index);                // Set output 0..(8*N - 1) HIGH
    void (*clear_bit)(hc74595_par* par, uint8_t pin_index);              // Set output 0..(8*N - 1) LOW
    void (*toggle_bit)(hc74595_par* par, uint8_t pin_index);             // Toggle output 0..(8*N - 1)
    void (*write_bit)(hc74595_par* par, uint8_t pin_index, uint8_t val); // Write 0/1 to output 0..(8*N - 1)
    uint8_t (*get_bit)(hc74595_par* par, uint8_t pin_index);             // Read shadow state of output bit
    void (*clear_all)(hc74595_par* par);                                 // Clear all outputs to 0
    void (*set_all)(hc74595_par* par);                                   // Set all outputs to 1
    void (*output_enable)(hc74595_par* par, uint8_t enable);             // Control OE pin (if wired)
    void (*bit_order)(hc74595_par* par, uint8_t order);                  // HC595_MSB_FIRST / HC595_LSB_FIRST
    void (*auto_latch)(hc74595_par* par, uint8_t enable);                // Defer latch for glitch-free multi-bit updates
} hc74595_run;

/*** Multi-Instance Handle ***/
typedef struct {
    hc74595_par par;
    hc74595_run* run;
} HC74595_Handle;

HC74595_Handle hc74595_enable(
    Atmega324A_GpioRegister* gpio,
    uint8_t ds_bit,
    uint8_t shcp_bit,
    uint8_t stcp_bit,
    uint8_t oe_bit,
    uint8_t mr_bit,
    uint8_t num_chips
);

#endif
/*** EOF ***/

