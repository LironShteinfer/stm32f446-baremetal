/*
 * uart.c - Interrupt-driven driver for USART2.
 *
 * Receive:  the ISR moves every byte from the data register to s_rx.
 *           main() takes bytes out with uart_getc().
 * Transmit: uart_putc() puts the byte in s_tx and enables the TXE interrupt.
 *           The ISR sends one byte per interrupt and turns the interrupt
 *           off again when the queue is empty.
 */
#include "uart.h"
#include "gpio.h"
#include "ringbuf.h"
#include "stm32f446xx.h"
#include "units.h"

#define UART_PORT       GPIOA
#define UART_TX_PIN     2U
#define UART_RX_PIN     3U
#define UART_AF         7U      /* AF7 = USART2 on PA2 and PA3 */

static uint8_t   s_rx_storage[UART_RX_BUFFER_SIZE];
static uint8_t   s_tx_storage[UART_TX_BUFFER_SIZE];
static ringbuf_t s_rx;          /* producer: ISR,  consumer: main */
static ringbuf_t s_tx;          /* producer: main, consumer: ISR  */

static volatile uint32_t s_rx_lost;

void uart_init(uint32_t pclk_hz, uint32_t baud, uint32_t priority)
{
    ringbuf_init(&s_rx, s_rx_storage, UART_RX_BUFFER_SIZE);
    ringbuf_init(&s_tx, s_tx_storage, UART_TX_BUFFER_SIZE);

    gpio_clock_enable(UART_PORT);
    gpio_set_mode(UART_PORT, UART_TX_PIN, GPIO_MODE_AF);
    gpio_set_mode(UART_PORT, UART_RX_PIN, GPIO_MODE_AF);
    gpio_set_af(UART_PORT, UART_TX_PIN, UART_AF);
    gpio_set_af(UART_PORT, UART_RX_PIN, UART_AF);

    RCC->APB1ENR |= RCC_APB1ENR_USART2EN;
    (void)RCC->APB1ENR;

    USART2->CR1 = 0U;                               /* disabled, 8 data bits   */
    USART2->CR2 = 0U;                               /* 1 stop bit              */
    USART2->CR3 = 0U;                               /* no flow control         */
    USART2->BRR = DIV_ROUND(pclk_hz, baud);         /* 16 MHz / 115200 = 139  */

    USART2->CR1 = USART_CR1_TE                      /* transmitter on          */
                | USART_CR1_RE                      /* receiver on             */
                | USART_CR1_RXNEIE                  /* interrupt on a new byte */
                | USART_CR1_UE;                     /* USART on                */

    NVIC_SetPriority(USART2_IRQn, priority);
    NVIC_EnableIRQ(USART2_IRQn);
}

void USART2_IRQHandler(void)
{
    uint32_t sr = USART2->SR;

    /* A byte arrived, or a byte arrived before the previous one was read
     * (overrun). Reading SR and then DR clears both flags. */
    if ((sr & (USART_SR_RXNE | USART_SR_ORE)) != 0U) {
        uint8_t byte = (uint8_t)USART2->DR;

        if ((sr & USART_SR_ORE) != 0U) {
            s_rx_lost++;                    /* hardware dropped a byte   */
        }
        if ((sr & USART_SR_RXNE) != 0U) {
            if (!ringbuf_put(&s_rx, byte)) {
                s_rx_lost++;                /* our queue was full        */
            }
        }
    }

    /* The data register is free, and we asked to be told about it */
    if (((sr & USART_SR_TXE) != 0U) &&
        ((USART2->CR1 & USART_CR1_TXEIE) != 0U)) {
        uint8_t byte;

        if (ringbuf_get(&s_tx, &byte)) {
            USART2->DR = byte;              /* writing DR clears TXE     */
        } else {
            USART2->CR1 &= ~USART_CR1_TXEIE;    /* nothing left to send  */
        }
    }
}

void uart_putc(char c)
{
    while (!ringbuf_put(&s_tx, (uint8_t)c)) {
        /* Queue full: the ISR is draining it, wait for a free slot */
    }

    /* CR1 is also modified by the ISR, so this read-modify-write
     * must not be interrupted. */
    uint32_t primask = __get_PRIMASK();
    __disable_irq();
    USART2->CR1 |= USART_CR1_TXEIE;
    __set_PRIMASK(primask);
}

void uart_puts(const char *s)
{
    while (*s != '\0') {
        uart_putc(*s);
        s++;
    }
}

bool uart_getc(char *c)
{
    uint8_t byte;

    if (!ringbuf_get(&s_rx, &byte)) {
        return false;
    }

    *c = (char)byte;
    return true;
}

uint32_t uart_rx_lost(void)
{
    return s_rx_lost;
}

/* printf() ends up here: the C library calls _write(), and _write() in
 * syscalls.c calls __io_putchar() for every character. */
int __io_putchar(int ch)
{
    uart_putc((char)ch);
    return ch;
}