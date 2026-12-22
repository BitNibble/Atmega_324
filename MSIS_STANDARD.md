# MSIS — Microcontroller System Interface Standard (AVR)
**Reference Implementation:** `ATmega324A` (`v1.1` — 3-Layer Modular Architecture)  
**Author:** Sergio Manuel Santos `<sergio.salazar.santos@gmail.com>`  
**License:** GNU General Public License  

---

## 1. Three-Layer Core Architecture (`atmega<chip>_*`)
Every target microcontroller is split into **three independent layers** across **7 lowercase core files**:

### Layer 1: Pure Hardware Register Map (`register` + `instance` + `dev`)

| File | Responsibility |
| :--- | :--- |
| `atmega<chip>_register.h` | `U_byte`, `U_dbyte`, and `<REG>_TypeDef` bitfield/byte unions matching the datasheet bit order (LSB -> MSB). |
| `atmega<chip>_instance.h` | `Atmega<Chip>_<Peripheral>` volatile structs with byte-exact `fill` padding matching SRAM/I/O addresses. |
| `atmega<chip>_dev.h` | `dev_atmega<chip>` pointer table typedef and `dev_atmega<chip>* dev(void)` declaration. |
| `atmega<chip>_dev.c` | Static `dev_atmega<chip>` base-address mapping table (`0x001A` .. `0x00FF`). |

### Layer 2: Standalone Interrupt Vector Table (`irq`)

| File | Responsibility |
| :--- | :--- |
| `atmega<chip>_irq.h` | `callback_t` (`void (*)(void)`), `IRQ_Handle` struct hierarchy, weak callback prototypes, and `IRQ_Handle *irq(void)`. |
| `atmega<chip>_irq.c` | All hardware `ISR(...)` definitions dispatching to `irq()->...` or falling back to `__attribute__((weak))` callbacks. |

### Layer 3: Unified Frontend & Utilities (`atmega<chip>` + `utils`)

| File | Responsibility |
| :--- | :--- |
| `atmega<chip>.h` | Master include hub (`<avr/io.h>`, `_dev.h`, `_irq.h`, `<util/atomic.h>`, `<util/delay.h>`) and helper prototypes. |
| `atmega<chip>_utils.c` | Clock/IVSEL timed routines, baud-rate formulas, bit-field/block helpers, and `ftdelayCycles` state machine. |

---

## 2. Register & Hardware Access Conventions
* **Base Unions (`atmega<chip>_register.h`):**
  * 8-bit register: `U_byte` (`par.bit0` .. `par.bit7`, `var`)
  * 16-bit register: `U_dbyte` (`par.l`, `par.h`, `var`)
  * Peripheral register: `<REG>_TypeDef` (e.g., `TCCR0A_TypeDef`, `UCSR0A_TypeDef`)
* **Hardware Access (`dev()`):**
  * Access hardware exclusively via `dev()-><peripheral>-><register>.<var|par>`.
  * Standard peripheral member names:
    * **Core:** `gpiar`, `cpu`, `bootload`, `eeprom`, `wdt`, `misc`, `jtag`
    * **GPIO:** `gpioa`, `gpiob`, `gpioc`, `gpiod`, `gpioe`, `gpiof`, `gpiog`
    * **Interrupts:** `exint`
    * **Timers:** `tc0`, `tc1`, `tc2`, `tc3`, `tc4`
    * **Analog:** `adc`, `ac`
    * **Comms:** `usart0`..`usart3`, `spi`, `twi`, `usb`

---

## 3. Interrupt Abstraction Rules (`atmega<chip>_irq.h/.c`)
1. **Single Vector Table:** Every `ISR(...)` for the MCU lives **only** inside `atmega<chip>_irq.c`. Peripheral drivers never define raw `ISR(...)` blocks.
2. **Runtime Hook + Weak Fallback:** Every vector checks its function pointer in `irq()` first, falling back to a weak default handler:
   ```c
   ISR(ADC_vect)
   {
       if (irq()->adc->complete != NULL)
           irq()->adc->complete();
       else
           adc_complete_callback();
   }
   ```
3. **Clean Teardown:** Every peripheral `disable()` function clears its assigned `irq()->...` pointer back to `NULL`.

---

## 4. Peripheral Driver Rules (`atmega<chip>_<periph>.h/.c`)
* **Single Include:** High-level peripheral headers only `#include "atmega<chip>.h"`. Low-level drivers that do not need utilities can `#include "atmega<chip>_dev.h"` and `"atmega<chip>_irq.h"` directly.
* **Singleton Handler Pattern:** Each peripheral exposes a lowercase accessor (`uart()`, `usart0()`, `spi()`, `twi()`, `adc()`, `ac()`, `exint()`, `tc0()`, etc.) returning a pointer to a static struct containing:
  * `.par` — configuration & runtime state parameters (`volatile` for ISR-shared fields).
  * V-table function pointers (`.enable`, `.read`, `.write`, `.disable`, etc.).
* **Hardware Safety Checklist:**
  * Clear power-reduction bits (`PRR0`/`PRR1`) before configuring peripheral registers; set them on `disable()`.
  * Wrap multi-byte register writes (16-bit `OCR1x`/`ICR1`/`ADC`, 10-bit `TC4H`), timed 4-cycle sequences (`CLKPR`, `IVCE`), and ISR-shared buffer operations in `ATOMIC_BLOCK(ATOMIC_RESTORESTATE)`.
  * Never use read-modify-write (`|=`) on Write-1-to-Clear (W1C) flag registers (`TIFR*`, `EIFR`, `PCIFR`, `ACI`, `ADIF`, `TWINT`, `FPF4`).
  * Bound all hardware polling loops (`SPIF`, `TWINT`, `UDRE`, `PLOCK`) with finite timeout counters.

---

## 5. New Chip Bring-Up Checklist
- [ ] Copy `atmega324a_*` files and rename to `atmega<chip>_*`.
- [ ] Verify every I/O address and `fill` gap in `atmega<chip>_instance.h` against the datasheet Register Summary (and add `_Static_assert(offsetof(...))` checks).
- [ ] Verify every vector name in `atmega<chip>_irq.c` against the datasheet Interrupt Vectors table and `avr/io*.h`.
- [ ] Verify timed sequences (`ClockPrescalerSelect`, `MoveInterruptsToBoot`) and `PRR` bit positions in `atmega<chip>_utils.c`.
- [ ] Compile with `-Wall -Wextra` to confirm zero warnings and zero duplicate vector symbols.
