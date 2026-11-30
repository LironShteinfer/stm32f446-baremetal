/*
 * led.h - The LED modes of the application.
 */
#ifndef LED_H_
#define LED_H_

typedef enum {
    LED_MODE_OFF,
    LED_MODE_SLOW,
    LED_MODE_FAST,
    LED_MODE_ON,
    LED_MODE_COUNT
} led_mode_t;

void        led_init(void);
void        led_set_mode(led_mode_t mode);
void        led_next_mode(void);
led_mode_t  led_get_mode(void);
const char *led_mode_name(led_mode_t mode);

#endif /* LED_H_ */