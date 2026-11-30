/*
 * led.c - The LED modes of the application, on top of the GPIO and TIM2 drivers.
 */
#include "led.h"
#include "board.h"
#include "gpio.h"
#include "timer.h"

static led_mode_t s_mode;

static const char *const s_names[LED_MODE_COUNT] = {
    "off", "slow", "fast", "on"
};

/* Runs inside TIM2_IRQHandler */
static void blink_isr(void)
{
    gpio_toggle(LED_PORT, LED_PIN);
}

void led_init(void)
{
    gpio_clock_enable(LED_PORT);
    gpio_set_mode(LED_PORT, LED_PIN, GPIO_MODE_OUTPUT);

    tim2_init(TIM2_CLK_HZ, BLINK_SLOW_MS, PRIO_BLINK);
    tim2_set_callback(blink_isr);

    led_set_mode(LED_MODE_OFF);
}

void led_set_mode(led_mode_t mode)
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
        mode = LED_MODE_OFF;
        gpio_write(LED_PORT, LED_PIN, false);
        break;
    }

    s_mode = mode;
}

void led_next_mode(void)
{
    led_set_mode((led_mode_t)((s_mode + 1U) % LED_MODE_COUNT));
}

led_mode_t led_get_mode(void)
{
    return s_mode;
}

const char *led_mode_name(led_mode_t mode)
{
    return (mode < LED_MODE_COUNT) ? s_names[mode] : "?";
}