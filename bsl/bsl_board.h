/**
 * @file    bsl_board.h
 * @brief   板级配置与板级服务（唯一按原理图改动的文件）。
 *
 * 引脚、极性、时钟、波特率全部集中在这里；业务代码只调 bsl_* 接口，不碰寄存器。
 *
 * 灯语依据 docs/reqs/led-indicator.md（REQ-LED-001 v1.4）：
 *   蓝 = 启动/加载指示（boot 用），绿 = 正常，红 = 异常。
 *   runtime 只负责「绿 1 Hz / 红 1 Hz」，具体判据由 app_led_fault_set() 置位。
 */
#ifndef BSL_BOARD_H
#define BSL_BOARD_H

#include <stdint.h>
#include "stm32f4xx_hal.h"

/* ------------------------------------------------------------- 指示灯 */
/*
 * 本板（野火 F429 挑战者 V2）是一颗 RGB 三色灯，共阳接 3V3、低电平点亮：
 *   R = PH10、G = PH11、B = PH12（参考工程 DTB `brd,gpio-leds`，active-low）。
 * 参考工程把这三脚复用成 TIM5_CH1/2/3（AF2，20 kHz）做亮度调节；runtime 的
 * 灯语只有"亮/灭"，用推挽 GPIO 直驱即可，不占 TIM5，也不与将来的调光抢外设。
 */
#define BSL_LED_RED_PORT    GPIOH
#define BSL_LED_RED_PIN     GPIO_PIN_10
#define BSL_LED_GREEN_PORT  GPIOH
#define BSL_LED_GREEN_PIN   GPIO_PIN_11
#define BSL_LED_BLUE_PORT   GPIOH
#define BSL_LED_BLUE_PIN    GPIO_PIN_12

/** 0 = 低电平点亮（共阳灌电流）；1 = 高电平点亮 */
#define BSL_LED_ACTIVE_HIGH 0

/* --------------------------------------------------------------- 串口 */
/* USART1：PA9 = TX，PA10 = RX，AF7，115200 8N1。日志与命令行共用这一路。 */
#define BSL_UART            USART1
#define BSL_UART_GPIO_PORT  GPIOA
#define BSL_UART_TX_PIN     GPIO_PIN_9
#define BSL_UART_RX_PIN     GPIO_PIN_10
#define BSL_UART_AF         GPIO_AF7_USART1
#define BSL_UART_BAUD       115200UL

/* --------------------------------------------------------------- 时钟 */
/**
 * 只从 HSI 起 PLL：不依赖板载晶振（板子焊的晶振型号未确认），换板子也能跑。
 * HSI 16 MHz / PLLM 16 = 1 MHz -> PLLN 336 = 336 MHz -> PLLP 2 = 168 MHz，PLLQ 7 = 48 MHz。
 * 将来要走 HSE，只改 bsl_board.c 的 clock_config()。
 */
#define BSL_PLL_M           16U
#define BSL_PLL_N           336U
#define BSL_PLL_P           RCC_PLLP_DIV2
#define BSL_PLL_Q           7U
#define BSL_SYSCLK_HZ       168000000UL

/* ----------------------------------------------------- 本镜像的链接基址 */
/**
 * runtime 运行在 A 槽（0x08020000）之后 128 字节处，
 * 这 128 字节是升级包头部，所以向量表基址是 0x08020080。
 * 必须与 project/stm32f429_runtime.ld 的 ORIGIN 保持一致。
 */
#define BSL_VTOR_BASE       0x08020080UL

/* --------------------------------------------------------------- 日志 */
/*
 * 板级只暴露 info/warn/error，等级过滤在 hal_log 里统一做；
 * 写口由 bsl_uart 在初始化时注册给 hal_log。格式化用 newlib-nano 的 vsnprintf。
 */
void bsl_log_info(const char *fmt, ...) __attribute__((format(printf, 1, 2)));
void bsl_log_warn(const char *fmt, ...) __attribute__((format(printf, 1, 2)));
void bsl_log_error(const char *fmt, ...) __attribute__((format(printf, 1, 2)));

/**
 * 板级初始化，必须在任何业务/内核代码之前调用一次：
 * HAL_Init -> 时钟 -> GPIO 时钟 -> 灯 -> 串口(注册日志写口) -> 重设 VTOR。
 * @return 0 成功；负值表示某一步失败（具体见日志）。
 */
int bsl_board_init(void);

/**
 * 把向量表指回本镜像（boot 跳转后、调试器直接下载后都需要）。
 * SystemInit 里已设过一次，这里再确认一次并校验。
 */
void bsl_board_set_vtor(void);

/** 本镜像实际生效的向量表基址。 */
uint32_t bsl_board_vtor(void);

/**
 * bsl_board_init 失败时的最后手段：串口还没通，只能让红灯约 5 Hz 快闪。
 * 内部是死循环，不返回。用裸循环延时，不依赖任何时基。
 */
void bsl_board_fatal_blink(void);

#endif /* BSL_BOARD_H */
