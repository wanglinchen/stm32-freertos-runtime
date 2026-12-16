#include "hal_uart.h"
#include "hal_gpio.h"

static void wait_txe(void)
{
    uint32_t guard = 1000000UL;
    while (!(USART1->SR & USART_SR_TXE) && guard--) { }
}

void hal_uart_init(uint32_t sysclk_hz, uint32_t baud)
{
    /* PA9 = USART1_TX (AF7)，PA10 = USART1_RX (AF7) */
    hal_gpio_config(GPIOA, 9,  GPIO_MODE_AF, GPIO_OTYPE_PP, GPIO_SPEED_HIGH, GPIO_PULL_UP);
    hal_gpio_config(GPIOA, 10, GPIO_MODE_AF, GPIO_OTYPE_PP, GPIO_SPEED_HIGH, GPIO_PULL_UP);

    GPIOA->AFR[1] &= ~((0xFUL << 4) | (0xFUL << 8));       /* AFRH[9..10] 清零 */
    GPIOA->AFR[1] |=  (0x7UL << 4) | (0x7UL << 8);         /* AF7 = USART1 */

    USART1->CR1 = 0;                                       /* 配置前先关外设 */
    USART1->BRR = (sysclk_hz + baud / 2U) / baud;
    USART1->CR1 = USART_CR1_TE | USART_CR1_RE | USART_CR1_UE;
}

void hal_uart_putc(char c)
{
    wait_txe();
    USART1->DR = (uint32_t)(uint8_t)c;
}

void hal_uart_puts(const char *s)
{
    while (*s) {
        if (*s == '\n') {
            hal_uart_putc('\r');
        }
        hal_uart_putc(*s++);
    }
}

void hal_uart_putu(uint32_t v)
{
    char buf[11];
    uint32_t i = 0;

    if (v == 0) {
        hal_uart_putc('0');
        return;
    }
    while (v && i < sizeof(buf)) {
        buf[i++] = (char)('0' + (v % 10U));
        v /= 10U;
    }
    while (i) {
        hal_uart_putc(buf[--i]);
    }
}

void hal_uart_puthex(uint32_t v)
{
    static const char digits[] = "0123456789ABCDEF";
    hal_uart_puts("0x");
    for (int shift = 28; shift >= 0; shift -= 4) {
        hal_uart_putc(digits[(v >> (uint32_t)shift) & 0xFUL]);
    }
}
