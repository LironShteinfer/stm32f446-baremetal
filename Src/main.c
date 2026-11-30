/*
 * main.c - Milestone v0.2: a command line over UART.
 *
 * Interrupts do the time-critical work, main() does the thinking:
 *   SysTick (1 ms)  time base and button debounce
 *   EXTI13          button edge
 *   TIM2            LED blinking
 *   USART2          bytes in and out, through ring buffers
 */
#include <stdio.h>
#include <string.h>
#include "board.h"
#include "units.h"
#include "systick.h"
#include "button.h"
#include "uart.h"
#include "cli.h"
#include "led.h"

static void cmd_led(int argc, char *argv[])
{
    if (argc <= CLI_ARG1) {
        printf("led is %s\r\n", led_mode_name(led_get_mode()));
        return;
    }

    for (int m = 0; m < (int)LED_MODE_COUNT; m++) {
        if (strcmp(argv[CLI_ARG1], led_mode_name((led_mode_t)m)) == 0) {
            led_set_mode((led_mode_t)m);
            printf("led -> %s\r\n", argv[CLI_ARG1]);
            return;
        }
    }

    printf("usage: led [off|slow|fast|on]\r\n");
}

static void cmd_uptime(int argc, char *argv[])
{
    (void)argc;
    (void)argv;

    uint32_t ms = millis();

    printf("up %lu.%03lu s\r\n",
           (unsigned long)(ms / MS_PER_S), (unsigned long)(ms % MS_PER_S));
}

static void cmd_stats(int argc, char *argv[])
{
    (void)argc;
    (void)argv;

    printf("uart rx lost: %lu\r\n", (unsigned long)uart_rx_lost());
}

static const cli_command_t s_commands[] = {
    { "led",    "show or set the LED mode: led [off|slow|fast|on]", cmd_led    },
    { "uptime", "time since reset",                                 cmd_uptime },
    { "stats",  "driver counters",                                  cmd_stats  },
};

int main(void)
{
    char c;

    /* Hardware floating point: enable the FPU before anything else */
    SCB->CPACR |= CPACR_FPU_FULL_ACCESS;

    systick_init(SYSCLK_HZ, PRIO_TICK);
    systick_set_callback(button_tick_1ms);

    led_init();
    button_init(PRIO_BUTTON);
    uart_init(PCLK1_HZ, UART_BAUD, PRIO_UART);

    printf("\r\nstm32f446-baremetal v0.2\r\n");
    cli_init(s_commands, (int)(sizeof(s_commands) / sizeof(s_commands[0])));

    for (;;) {
        if (button_was_pressed()) {
            led_next_mode();
        }

        while (uart_getc(&c)) {
            cli_process_char(c);
        }

        __WFI();    
    }
}