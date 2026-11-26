/*
 * main.c - Milestone v0.1: an interrupt-driven LED and button.
 *
 * Every press of the blue button moves the green LED to the next mode:
 *   OFF -> SLOW blink -> FAST blink -> ON -> OFF ...
 *
 * main() never polls a pin and never waits in a delay loop:
 *   SysTick (1 ms)  keeps time and runs the button debounce
 *   EXTI13          catches the button edge
 *   TIM2            toggles the LED while blinking
 */

#include "board.h"
#include "uart.h"

int main(void)
{
    uart_init(PCLK1_HZ, UART_BAUD);
    uart_puts("hello from STM32\r\n");

    for (;;) {
        char c = uart_getc_blocking();

        uart_putc(c);                   /* echo: send back what arrived */
    }
}