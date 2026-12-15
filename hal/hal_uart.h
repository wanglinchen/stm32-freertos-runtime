/**
 * @file    hal_uart.h
 * @brief   USART1 阻塞式输出（PA9 = TX，复用功能 AF7）。
 */
#ifndef HAL_UART_H
#define HAL_UART_H

#include <stdint.h>

void hal_uart_init(uint32_t sysclk_hz, uint32_t baud);

void hal_uart_putc(char c);
void hal_uart_puts(const char *s);
void hal_uart_putu(uint32_t v);
void hal_uart_puthex(uint32_t v);

#endif /* HAL_UART_H */
