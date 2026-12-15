#include "atmega324a_irq.h"
#include <avr/io.h>
#include <avr/interrupt.h>

void my_uart0_rx(void) {
    uint8_t data = UDR0; // Reading UDR0 clears RXC0 flag
    // ...
}

void my_timer1_tick(void) {
    // 1ms tick handler
}

int main(void) {
    irq()->uart->usart0->rxc    = my_uart0_rx;
    irq()->timer->timer1->compa = my_timer1_tick;

    sei(); // Enable global interrupts
    while (1) {
        // ...
    }
}


