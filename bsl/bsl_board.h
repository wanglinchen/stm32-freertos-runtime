/**
 * @file    bsl_board.h
 * @brief   板级配置（唯一需要按自己的原理图改动的文件）。
 *
 * 默认值只是占位：PB0 = 蓝灯、PB1 = 绿灯、高电平点亮。
 * 换成真实板子时，只改下面 4 个宏 + LED 极性宏即可，其余代码不用动。
 */
#ifndef BSL_BOARD_H
#define BSL_BOARD_H

#include <stdint.h>
#include "stm32f4_regs.h"

/* ------------------------------------------------------------- 指示灯 */
#define BSL_LED_BLUE_PORT   GPIOB
#define BSL_LED_BLUE_PIN    0U
#define BSL_LED_GREEN_PORT  GPIOB
#define BSL_LED_GREEN_PIN   1U

/** 1 = 高电平点亮（引脚输出 1 时灯亮）；0 = 低电平点亮 */
#define BSL_LED_ACTIVE_HIGH 1

/* --------------------------------------------------------------- 时钟 */
/** boot 只用 HSI 16 MHz、不开 PLL，不依赖外部晶振 */
#define BSL_SYSCLK_HZ       16000000UL
#define BSL_UART_BAUD       115200UL

/* ----------------------------------------------------- 本镜像的链接基址 */
/**
 * runtime 运行在 app 区（0x08010000）之后 128 字节处，
 * 这 128 字节是升级包头部，所以向量表基址是 0x08010080。
 * 必须与 project/stm32f429_runtime.ld 的 ORIGIN 保持一致。
 */
#define BSL_VTOR_BASE       0x08010080UL

void bsl_board_init(void);

#endif /* BSL_BOARD_H */
