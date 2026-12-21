\# MSIS — Microcontroller System Interface Standard (AVR)

\*\*Reference Implementation:\*\* `ATmega324A` (`v1.0`)  

\*\*Author:\*\* Sergio Manuel Santos `<sergio.salazar.santos@gmail.com>`  

\*\*License:\*\* GNU General Public License  



\---



\## 1. Core File Layout (`atmega<chip>\_\*`)

Every target microcontroller consists of \*\*6 core files\*\* using strictly \*\*lowercase\*\* filenames:



| File | Responsibility |

| :--- | :--- |

| `atmega<chip>\_register.h` | `U\_byte`, `U\_dbyte`, and `<REG>\_TypeDef` bitfield/byte unions matching the datasheet bit order (LSB -> MSB). |

| `atmega<chip>\_instance.h` | `Atmega<Chip>\_<Peripheral>` volatile structs with byte-exact `fill` padding matching SRAM/I/O addresses. |

| `atmega<chip>\_irq.h` | `callback\_t` (`void (\*)(void)`), `IRQ\_Handle` struct hierarchy, weak callback prototypes, and `IRQ\_Handle \*irq(void)`. |

| `atmega<chip>\_irq.c` | All hardware `ISR(...)` definitions dispatching to `irq()->...` or falling back to `\_\_attribute\_\_((weak))` callbacks. |

| `atmega<chip>.h` | Master include hub (`<avr/io.h>`, `\_instance.h`, `\_irq.h`, `<util/atomic.h>`), `dev\_atmega<chip>`, `dev()`, and helper prototypes. |

| `atmega<chip>.c` | Static `dev\_atmega<chip>` instance table, system clock/IVSEL routines, and bit-manipulation/delay helpers. |



\---



\## 2. Register \& Instance Conventions

\* \*\*Base Unions (`atmega<chip>\_register.h`):\*\*

&#x20; \* 8-bit register: `U\_byte` (`par.bit0` .. `par.bit7`, `var`)

&#x20; \* 16-bit register: `U\_dbyte` (`par.l`, `par.h`, `var`)

&#x20; \* Peripheral register: `<REG>\_TypeDef` (e.g., `TCCR0A\_TypeDef`, `UCSR0A\_TypeDef`)

\* \*\*Hardware Instance Map (`atmega<chip>.h`):\*\*

&#x20; \* Declare `typedef const struct { ... } dev\_atmega<chip>;` so the pointer table resides in `.rodata` (Flash) with zero SRAM cost.

&#x20; \* Access hardware exclusively via the singleton getter: `dev()-><peripheral>-><register>.<var|par>`.

&#x20; \* Standard peripheral member names:

&#x20;   \* \*\*Core:\*\* `gpiar`, `cpu`, `bootload`, `eeprom`, `wdt`, `misc`, `jtag`

&#x20;   \* \*\*GPIO:\*\* `gpioa`, `gpiob`, `gpioc`, `gpiod`, `gpioe`, `gpiof`, `gpiog`

&#x20;   \* \*\*Interrupts:\*\* `exint`

&#x20;   \* \*\*Timers:\*\* `tc0`, `tc1`, `tc2`, `tc3`, `tc4`

&#x20;   \* \*\*Analog:\*\* `adc`, `ac`

&#x20;   \* \*\*Comms:\*\* `usart0`..`usart3`, `spi`, `twi`, `usb`



\---



\## 3. Interrupt Abstraction Rules (`atmega<chip>\_irq.h/.c`)

1\. \*\*Single Vector Table:\*\* Every `ISR(...)` for the MCU lives \*\*only\*\* inside `atmega<chip>\_irq.c`. Peripheral drivers never define raw `ISR(...)` blocks.

2\. \*\*Runtime Hook + Weak Fallback:\*\* Every vector checks its function pointer in `irq()` first, falling back to a weak default handler:

&#x20;  ```c

&#x20;  ISR(ADC\_vect)

&#x20;  {

&#x20;      if (irq()->adc->complete != NULL)

&#x20;          irq()->adc->complete();

&#x20;      else

&#x20;          adc\_complete\_callback();

&#x20;  }

&#x20;  ```

3\. \*\*Clean Teardown:\*\* Every peripheral `disable()` function clears its assigned `irq()->...` pointer back to `NULL`.



\---



\## 4. Peripheral Driver Rules (`atmega<chip>\_<periph>.h/.c`)

\* \*\*Single Include:\*\* Peripheral headers only `#include "atmega<chip>.h"`.

\* \*\*Singleton Handler Pattern:\*\* Each peripheral exposes a lowercase accessor (`uart()`, `usart0()`, `spi()`, `twi()`, `adc()`, `ac()`, `exint()`, `tc0()`, etc.) returning a pointer to a static struct containing:

&#x20; \* `.par` — configuration \& runtime state parameters (`volatile` for ISR-shared fields).

&#x20; \* V-table function pointers (`.enable`, `.read`, `.write`, `.disable`, etc.).

\* \*\*Hardware Safety Checklist:\*\*

&#x20; \* Clear power-reduction bits (`PRR0`/`PRR1`) before configuring peripheral registers; set them on `disable()`.

&#x20; \* Wrap multi-byte register writes (16-bit `OCR1x`/`ICR1`/`ADC`, 10-bit `TC4H`), timed 4-cycle sequences (`CLKPR`, `IVCE`), and ISR-shared buffer operations in `ATOMIC\_BLOCK(ATOMIC\_RESTORESTATE)`.

&#x20; \* Never use read-modify-write (`|=`) on Write-1-to-Clear (W1C) flag registers (`TIFR\*`, `EIFR`, `PCIFR`, `ACI`, `ADIF`, `TWINT`, `FPF4`).

&#x20; \* Bound all hardware polling loops (`SPIF`, `TWINT`, `UDRE`, `PLOCK`) with finite timeout counters.



\---



\## 5. New Chip Bring-Up Checklist

\- \[ ] Copy `atmega324a\_\*` files and rename to `atmega<chip>\_\*`.

\- \[ ] Verify every I/O address and `fill` gap in `atmega<chip>\_instance.h` against the datasheet Register Summary.

\- \[ ] Verify every vector name in `atmega<chip>\_irq.c` against the datasheet Interrupt Vectors table and `avr/io\*.h`.

\- \[ ] Verify timed sequences (`ClockPrescalerSelect`, `MoveInterruptsToBoot`) and `PRR` bit positions.

\- \[ ] Compile with `-Wall -Wextra` to confirm zero warnings and zero duplicate vector symbols.





