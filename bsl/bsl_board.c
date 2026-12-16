#include "bsl_board.h"
#include "bsl_led.h"
#include "hal_time.h"
#include "hal_uart.h"

static void clock_init(void)
{
    /* 强制回 HSI：不依赖板载晶振，也不动 PLL */
    RCC_CR |= RCC_CR_HSION;
    while (!(RCC_CR & RCC_CR_HSIRDY)) { }

    RCC_CFGR = (RCC_CFGR & ~RCC_CFGR_SWS_MASK) | RCC_CFGR_SW_HSI;
    while ((RCC_CFGR & RCC_CFGR_SWS_MASK) != RCC_CFGR_SWS_HSI) { }

    /* APB1/APB2 不分频，保证 SysTick 与串口波特率换算简单 */
    RCC_CFGR |= RCC_CFGR_PPRE1_DIV1 | RCC_CFGR_PPRE2_DIV1;

    RCC_AHB1ENR |= RCC_AHB1ENR_GPIOAEN | RCC_AHB1ENR_GPIOBEN |
                   RCC_AHB1ENR_GPIOCEN | RCC_AHB1ENR_GPIODEN |
                   RCC_AHB1ENR_GPIOEEN | RCC_AHB1ENR_GPIOFEN |
                   RCC_AHB1ENR_GPIOGEN | RCC_AHB1ENR_GPIOHEN;
    RCC_APB2ENR |= RCC_APB2ENR_USART1EN;
}

void bsl_board_init(void)
{
    clock_init();

    /* 本镜像可能被 boot 跳转进来，也可能被调试器直接下载运行，两种情况都自洽 */
    SCB_VTOR = BSL_VTOR_BASE;
    cpu_dsb();
    cpu_isb();

    hal_time_init(BSL_SYSCLK_HZ);
    bsl_led_init();
    hal_uart_init(BSL_SYSCLK_HZ, BSL_UART_BAUD);

    /* boot 在跳转前 cpsid i 关闭了总中断，应用必须自己打开，否则 SysTick 不计数 */
    cpu_enable_irq();
}
