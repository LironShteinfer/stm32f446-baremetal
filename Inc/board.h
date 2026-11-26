



#ifndef BOARD_H_
#define BOARD_H_

#include "stm32f446xx.h"

/* Clocks: after reset the MCU runs from the internal 16 MHz oscillator (HSI),
 * and both APB prescalers are 1, so every bus runs at 16 MHz. */
#define SYSCLK_HZ       16000000UL
#define PCLK1_HZ        SYSCLK_HZ    
#define TIM2_CLK_HZ     PCLK1_HZ

/* Console: USART2 through the ST-LINK virtual COM port */
#define UART_BAUD       115200UL

/* User LED LD2: PA5, active high */
#define LED_PORT        GPIOA
#define LED_PIN         5U

/* User button B1: PC13, active low (pressed = 0), pull-up is on the board */
#define BTN_PORT        GPIOC
#define BTN_PIN         13U

/* FPU access: CPACR fields CP10 (bits 21:20) and CP11 (bits 23:22) = 11 */
#define CPACR_FPU_FULL_ACCESS   ((3UL << 20) | (3UL << 22))

/* LED blink periods */
#define BLINK_SLOW_MS   500U
#define BLINK_FAST_MS   100U

/* Interrupt priorities (lower number = higher priority, 0..15) */
#define PRIO_TICK       5U   
#define PRIO_BUTTON     5U   
#define PRIO_UART       6U
#define PRIO_BLINK      7U

#endif /* BOARD_H_ */