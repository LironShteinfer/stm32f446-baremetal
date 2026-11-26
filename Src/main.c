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
#include "gpio.h"
#include "systick.h"
#include "timer.h"
#include "button.h"

typedef enum {
    LED_MODE_OFF,
    LED_MODE_SLOW,
    LED_MODE_FAST,
    LED_MODE_ON,
    LED_MODE_COUNT
} led_mode_t;

/* Runs inside TIM2_IRQHandler */
static void blink_isr(void)
{
    gpio_toggle(LED_PORT, LED_PIN);
}

static void led_apply_mode(led_mode_t mode)
{
    tim2_stop();

    switch (mode) {
    case LED_MODE_SLOW:
        tim2_set_period_ms(BLINK_SLOW_MS);
        tim2_start();
        break;
    case LED_MODE_FAST:
        tim2_set_period_ms(BLINK_FAST_MS);
        tim2_start();
        break;
    case LED_MODE_ON:
        gpio_write(LED_PORT, LED_PIN, true);
        break;
    case LED_MODE_OFF:
    default:
        gpio_write(LED_PORT, LED_PIN, false);
        break;
    }
}

int main(void)
{
    led_mode_t mode = LED_MODE_OFF;

    
    SCB->CPACR |= CPACR_FPU_FULL_ACCESS;

    gpio_clock_enable(LED_PORT);
    gpio_set_mode(LED_PORT, LED_PIN, GPIO_MODE_OUTPUT);

    systick_init(SYSCLK_HZ, PRIO_TICK);
    systick_set_callback(button_tick_1ms);

    tim2_init(TIM2_CLK_HZ, BLINK_SLOW_MS, PRIO_BLINK);
    tim2_set_callback(blink_isr);

    button_init(PRIO_BUTTON);

    led_apply_mode(mode);

    for (;;) {
        if (button_was_pressed()) {
            mode = (led_mode_t)((mode + 1U) % LED_MODE_COUNT);
            led_apply_mode(mode);
        }

        __WFI();    /* sleep until the next interrupt */
    }
}