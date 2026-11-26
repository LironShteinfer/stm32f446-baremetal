/*
 * uart.h - version 1: polling.
 */
#ifndef UART_H_
#define UART_H_

#include <stdint.h>

void uart_init(uint32_t pclk_hz, uint32_t baud);
void uart_putc(char c);
void uart_puts(const char *s);
char uart_getc_blocking(void);      

#endif /* UART_H_ */