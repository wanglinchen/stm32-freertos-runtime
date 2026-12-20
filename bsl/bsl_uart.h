/**
 * @file    bsl_uart.h
 * @brief   调试串口（USART1 / PA9 / PA10 / 115200 8N1）。
 *
 * 输出是**阻塞轮询**发送：几十字节的日志在 168 MHz 上耗时 <1 ms，
 * 换来的是"任何上下文都能打日志"（任务、中断、调度器启动前），也不会踩 DMA 描述符。
 */
#ifndef BSL_UART_H
#define BSL_UART_H

/**
 * 初始化 USART1（含 MSP：时钟、GPIO、AF 复用）。
 * @return 0 成功，负值失败。
 */
int bsl_uart_init(void);

/**
 * 写一段字节，签名与 hal_log 的写口一致，可直接注册给 hal_log。
 * @return 实际写出的字节数（阻塞发送，等于 len）。
 */
int bsl_uart_write(const char *buf, int len);

/** 写以 \0 结尾的字符串。 */
void bsl_uart_puts(const char *s);

#endif /* BSL_UART_H */
