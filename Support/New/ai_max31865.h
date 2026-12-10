/**********************************************************************
    MAX31865 (PT100 / PT1000 Precision RTD Temperature SPI Sensor)
Author:   <sergio.salazar.santos@gmail.com>
License:  GNU General Public License
Hardware: Atmega324A (SPI Mode 1 / Mode 3)
Date:     10/12/2026
**********************************************************************/
#ifndef _MAX31865_H_
	#define _MAX31865_H_

/*** Library ***/
#include "atmega324a.h"
#include "atmega324a_spi.h"
#include <math.h>

/*** Constant & Macro ***/
// Register Map (Read = 0x00..0x07, Write = 0x80 | reg)
#define MAX31865_REG_CONFIG       0x00
#define MAX31865_REG_RTD_MSB      0x01
#define MAX31865_REG_RTD_LSB      0x02
#define MAX31865_REG_HFAULT_MSB   0x03
#define MAX31865_REG_HFAULT_LSB   0x04
#define MAX31865_REG_LFAULT_MSB   0x05
#define MAX31865_REG_LFAULT_LSB   0x06
#define MAX31865_REG_FAULT_STAT   0x07
#define MAX31865_WRITE_MASK       0x80U

// Configuration Bits
#define MAX31865_CFG_VBIAS        (1U << 7) // 1 = VBIAS ON
#define MAX31865_CFG_AUTO_CONV    (1U << 6) // 1 = Auto continuous conversion
#define MAX31865_CFG_1SHOT        (1U << 5) // 1 = Trigger single conversion (auto-clears)
#define MAX31865_CFG_3WIRE        (1U << 4) // 1 = 3-wire RTD, 0 = 2-wire or 4-wire RTD
#define MAX31865_CFG_FAULT_CLEAR  (1U << 1) // 1 = Clear fault status bits
#define MAX31865_CFG_50HZ_FILTER  (1U << 0) // 1 = 50 Hz notch filter (Europe), 0 = 60 Hz

// Wiring Modes
#define MAX31865_2WIRE            0U
#define MAX31865_3WIRE            1U
#define MAX31865_4WIRE            0U

// Standard PT100 / PT1000 Constants
#define MAX31865_PT100_R0         100.0f
#define MAX31865_PT100_RREF       430.0f    // Standard Rref on GY-MAX31865 PT100 boards
#define MAX31865_PT1000_R0        1000.0f
#define MAX31865_PT1000_RREF      4300.0f   // Standard Rref on GY-MAX31865 PT1000 boards

/*** Parameters (Per-Instance State) ***/
typedef struct {
    SPI_Handler* spi;
    Atmega324A_GpioRegister* cs_gpio;
    uint8_t cs_mask;

    uint8_t wire_mode;         // MAX31865_2WIRE / 3WIRE / 4WIRE
    uint8_t filter_50hz;       // 1 = 50 Hz filter (Europe), 0 = 60 Hz filter
    float r0_ohms;             // 100.0f (PT100) or 1000.0f (PT1000)
    float rref_ohms;           // Reference resistor on PCB (430.0f or 4300.0f)

    uint16_t raw_rtd;          // 15-bit ADC RTD ratio code (0..32767)
    float resistance_ohms;     // Measured RTD resistance in Ohms
    float temperature_c;       // Callendar-Van Dusen temperature in °C
    uint8_t fault_status;      // Hardware fault byte (0 = OK)
} max31865_par;

/*** V-Table (Shared in Flash) ***/
typedef const struct {
    uint16_t (*read_raw)(max31865_par* par);
    float (*read_resistance)(max31865_par* par);
    float (*read_temperature)(max31865_par* par);
    uint8_t (*read_fault)(max31865_par* par);
    void (*clear_fault)(max31865_par* par);
    void (*set_filter_50hz)(max31865_par* par, uint8_t enable_50hz);
} max31865_run;

/*** Multi-Instance Handle ***/
typedef struct {
    max31865_par par;
    max31865_run* run;
} MAX31865_Handle;

MAX31865_Handle max31865_enable(
    Atmega324A_GpioRegister* cs_gpio,
    uint8_t cs_bit,
    uint8_t wire_mode,
    float r0_ohms,
    float rref_ohms
);

#endif
/*** EOF ***/

