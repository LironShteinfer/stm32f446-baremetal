/*
 * uart.c - version 1: polling. The CPU waits for every byte.
 */
#include "uart.h"
#include "gpio.h"
#include "units.h"
#include "stm32f446xx.h"

#define UART_PORT       GPIOA
#define UART_TX_PIN     2U
#define UART_RX_PIN     3U
#define UART_AF         7U      

void uart_init(uint32_t pclk_hz, uint32_t baud)
{
    gpio_clock_enable(UART_PORT);
    gpio_set_mode(UART_PORT, UART_TX_PIN, GPIO_MODE_AF);
    gpio_set_mode(UART_PORT, UART_RX_PIN, GPIO_MODE_AF);
    gpio_set_af(UART_PORT, UART_TX_PIN, UART_AF);
    gpio_set_af(UART_PORT, UART_RX_PIN, UART_AF);

    RCC->APB1ENR |= RCC_APB1ENR_USART2EN;
    (void)RCC->APB1ENR;

    USART2->BRR = DIV_ROUND(pclk_hz, baud);         
    USART2->CR1 = USART_CR1_TE | USART_CR1_RE | USART_CR1_UE;
}

void uart_putc(char c)
{
    while ((USART2->SR & USART_SR_TXE) == 0U) {
        
    }
    USART2->DR = (uint8_t)c;
}

void uart_puts(const char *s)
{
    while (*s != '\0') {
        uart_putc(*s);
        s++;
    }
}

char uart_getc_blocking(void)
{
    while ((USART2->SR & USART_SR_RXNE) == 0U) {
        
    }
    return (char)USART2->DR;                       
}