/*
 * uart.h - Interrupt-driven driver for USART2.
 */
#ifndef UART_H_
#define UART_H_

#include <stdint.h>
#include <stdbool.h>

#define UART_RX_BUFFER_SIZE     128U    /* must be a power of two */
#define UART_TX_BUFFER_SIZE     256U    /* must be a power of two */

void uart_init(uint32_t pclk_hz, uint32_t baud, uint32_t priority);

/* Transmit: returns as soon as the data is queued. Waits only when the
 * queue is full, so do not call these from an ISR. */
void uart_putc(char c);
void uart_puts(const char *s);

/* Receive: never waits. Returns false when nothing has arrived. */
bool uart_getc(char *c);

/* Bytes lost because main did not read fast enough */
uint32_t uart_rx_lost(void);

#endif /* UART_H_ */