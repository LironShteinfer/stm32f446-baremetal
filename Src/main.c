/*
 * main.c - test for lesson 3.4: the UART driven by interrupts.
 *
 * Echo, with a main loop that sleeps 100 ms every round. The ISR keeps
 * receiving into the ring buffer meanwhile, so no byte is lost.
 */
#include "board.h"
#include "systick.h"
#include "uart.h"

#define FAKE_WORK_MS    100U        /* main is busy, the ISR is not */

int main(void)
{
    char c;

    systick_init(SYSCLK_HZ, PRIO_TICK);
    uart_init(PCLK1_HZ, UART_BAUD, PRIO_UART);
    uart_puts("hello from STM32, now with interrupts\r\n");

    for (;;) {
        while (uart_getc(&c)) {         /* everything that arrived so far */
            uart_putc(c);
        }
        delay_ms(FAKE_WORK_MS);
    }
}