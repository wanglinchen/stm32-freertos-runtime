/**
 * @file    bsl_board.c
 * @brief   板级初始化：HAL 起步、时钟、灯、串口、向量表。
 *
 * 启动顺序（与启动文件衔接）：
 *   Reset_Handler -> SystemInit（开 FPU、钉 VTOR）-> __libc_init_array -> main()
 *   main() 第一件事就是 bsl_board_init()：先清 RCC 残留状态，再由 HAL_Init()
 *   内部的 HAL_SystemClock_Config() 把时钟配到 168 MHz，之后 osl_init()
 *   才能按 168 MHz 算 tick。
 */
#include <stdarg.h>
#include <stdio.h>

#include "bsl_board.h"
#include "bsl_beep.h"
#include "bsl_led.h"
#include "bsl_uart.h"
#include "hal_log.h"

#define BSL_LOG_MOD "bsl"

/**
 * @brief 覆盖 HAL 的弱回调，故意**不启动** SysTick。
 *
 * HAL_Init() 默认会调 HAL_InitTick() 起 1 ms SysTick 中断。本工程的 SysTick 归
 * FreeRTOS（port.c 里是强符号 SysTick_Handler），调度器启动前若 SysTick 已经在跳，
 * 中断会进 xPortSysTickHandler 去碰还没初始化的就绪表 —— 表现为 HardFault 或静默挂死。
 * 所以这里只放行、不计数：HAL_Delay() 因此不可用，延时一律用 osl_delay_ms()。
 */
HAL_StatusTypeDef HAL_InitTick(uint32_t TickPriority)
{
    (void)TickPriority;
    return HAL_OK;
}

/* ------------------------------------------------------------------ 日志 */
static void bsl_vlog(uint8_t level, const char *fmt, va_list ap)
{
    char buf[128];
    int n = vsnprintf(buf, sizeof(buf), fmt, ap);

    if (n <= 0) {
        return;
    }
    if (n >= (int)sizeof(buf)) {
        n = (int)sizeof(buf) - 1;   /* vsnprintf 已截断并补 \0，这里只修正长度 */
    }
    hal_log_mod_puts(level, BSL_LOG_MOD, buf);
}

void bsl_log_info(const char *fmt, ...)
{
    va_list ap;
    va_start(ap, fmt);
    bsl_vlog(HAL_LOG_LEVEL_INFO, fmt, ap);
    va_end(ap);
}

void bsl_log_warn(const char *fmt, ...)
{
    va_list ap;
    va_start(ap, fmt);
    bsl_vlog(HAL_LOG_LEVEL_WARN, fmt, ap);
    va_end(ap);
}

void bsl_log_error(const char *fmt, ...)
{
    va_list ap;
    va_start(ap, fmt);
    bsl_vlog(HAL_LOG_LEVEL_ERROR, fmt, ap);
    va_end(ap);
}

/* ------------------------------------------------------------------ 时钟 */
/**
 * 时钟的**单一所有者**是 HAL_Init() 内部的 HAL_SystemClock_Config()：
 * HSE 25 MHz -> PLL -> 168 MHz（PLLQ=7 同时给 USB/SDIO 48 MHz），
 * 见 hal/periph/src/stm32f4xx_hal.c 与 hal/chip/startup 的说明。
 *
 * bsl 曾经在这里再配一遍 HSI 16 MHz -> PLL -> 168 MHz，实机验证证明这一步
 * 必失败：HAL 已经把 PLL 打开并切成了 SYSCLK，第二次配置要求先关掉
 * "正在当 SYSCLK 的 PLL"，HAL_RCC_OscConfig 内部等待最终超时返回 HAL_ERROR，
 * bsl_board_init 返回 -2，main 停机 —— 现象是 boot 打印完 "jumping to slot A"
 * 之后串口彻底静默、红灯也不亮（连日志都还没起来）。所以这里不再碰时钟，
 * 只把"别人留下的 RCC 状态"清干净。
 */
static void rcc_prepare(void)
{
    /* 冷启动（复位后）SYSCLK=HSI、PLL 关，直接跳过，不动任何寄存器；
     * boot 跳转、调试器软启动、上一个镜像按别的参数配过 PLL 时，
     * 先把 RCC 退回复位默认，HAL 那份配置才有干净的起点。 */
    if (((RCC->CFGR & RCC_CFGR_SWS) != RCC_CFGR_SWS_HSI) ||
        ((RCC->CR & RCC_CR_PLLON) != 0U)) {
        HAL_RCC_DeInit();
    }
}

/* -------------------------------------------------------------- 向量表 */
/* 链接脚本里 `__rom_start = ORIGIN(FLASH)`，A 槽构建是 0x08020080、
 * B 槽是 0x08080080。用符号取值而不是写死宏，换槽构建不用改代码。 */
extern uint32_t __rom_start;

void bsl_board_set_vtor(void)
{
    SCB->VTOR = (uint32_t)&__rom_start;
    __DSB();
    __ISB();
}

uint32_t bsl_board_vtor(void)
{
    return SCB->VTOR;
}

/* ------------------------------------------------------------ 初始化入口 */
int bsl_board_init(void)
{
    /* HAL_Init() 里会配时钟（HSE -> 168 MHz）；先把 RCC 退回干净状态，
     * 保证冷启动 / boot 跳转 / 调试器软启动三种入口走同一条路。 */
    rcc_prepare();

    if (HAL_Init() != HAL_OK) {
        return -1;                          /* 此时还没有串口，只能靠返回值报错 */
    }

    /* boot 跳转过来时向量表还指着 boot；HAL_Init 前后都可能被中断，先钉住。 */
    bsl_board_set_vtor();

    /* 三色灯在 GPIOH（PH10/11/12），串口、蜂鸣器的时钟在 MspInit 里单独开。 */
    __HAL_RCC_GPIOA_CLK_ENABLE();
    __HAL_RCC_GPIOH_CLK_ENABLE();
    __HAL_RCC_GPIOI_CLK_ENABLE();          /* PI11 = 蜂鸣器 */

    bsl_led_init();
    bsl_beep_init();                        /* v1.9：上电即静音，故障才限时滴滴 */

    if (bsl_uart_init() != 0) {
        return -3;
    }

    /* 从此 hal_log 的每一条日志都从 USART1 出去。 */
    hal_log_set_writer(bsl_uart_write);
    hal_log_set_level(HAL_LOG_LEVEL_DEFAULT);

    bsl_log_info("board init: sysclk=%lu Hz, vtor=0x%08lx, uart=%lu 8N1",
                 (unsigned long)SystemCoreClock,
                 (unsigned long)bsl_board_vtor(),
                 (unsigned long)BSL_UART_BAUD);

    if (bsl_board_vtor() != (uint32_t)&__rom_start) {
        /* 走到这里说明链接基址与 VTOR 不一致，中断一定跑飞。 */
        bsl_log_error("vtor mismatch: expect 0x%08lx", (unsigned long)(uint32_t)&__rom_start);
        return -4;
    }
    return 0;
}

void bsl_board_fatal_blink(void)
{
    /* 红灯在 PH10（bsl_board.h 的 BSL_LED_RED_PIN），低电平点亮。
     * 这里只开 GPIOH 时钟、把 PH10 配成推挽输出，然后裸循环翻转——
     * 此刻时钟/时基/串口都可能还是坏的，不能借用 HAL_Delay 或 osl_delay_ms。 */
    const uint32_t pin = 10U;

    RCC->AHB1ENR |= RCC_AHB1ENR_GPIOHEN;
    GPIOH->MODER = (GPIOH->MODER & ~(3UL << (pin * 2U))) | (1UL << (pin * 2U));

    for (;;) {
        GPIOH->ODR ^= (1UL << pin);
        for (volatile uint32_t i = 0U; i < 200000U; ++i) {
            /* 空转：16 MHz 下约 100 ms，人眼看到的是 ~5 Hz 快闪 */
        }
    }
}
