/**
 * @file    bsl_uart.c
 * @brief   调试串口实现（ST HAL UART，阻塞轮询发送）。
 */
#include <string.h>
#include "bsl_uart.h"
#include "bsl_board.h"

static UART_HandleTypeDef s_uart;

/* HAL 的弱回调：外设时钟与引脚复用都在这里开，别的文件不用管 USART1 接在哪。 */
void HAL_UART_MspInit(UART_HandleTypeDef *huart)
{
    GPIO_InitTypeDef gpio = {0};

    if (huart->Instance != BSL_UART) {
        return;
    }

    __HAL_RCC_USART1_CLK_ENABLE();
    __HAL_RCC_GPIOA_CLK_ENABLE();

    gpio.Pin       = (uint32_t)(BSL_UART_TX_PIN | BSL_UART_RX_PIN);
    gpio.Mode      = GPIO_MODE_AF_PP;
    gpio.Pull      = GPIO_PULLUP;
    gpio.Speed     = GPIO_SPEED_FREQ_VERY_HIGH;
    gpio.Alternate = BSL_UART_AF;
    HAL_GPIO_Init(BSL_UART_GPIO_PORT, &gpio);
}

int bsl_uart_init(void)
{
    s_uart.Instance          = BSL_UART;
    s_uart.Init.BaudRate     = BSL_UART_BAUD;
    s_uart.Init.WordLength   = UART_WORDLENGTH_8B;
    s_uart.Init.StopBits     = UART_STOPBITS_1;
    s_uart.Init.Parity       = UART_PARITY_NONE;
    s_uart.Init.Mode         = UART_MODE_TX_RX;
    s_uart.Init.HwFlowCtl    = UART_HWCONTROL_NONE;
    s_uart.Init.OverSampling = UART_OVERSAMPLING_16;

    return (HAL_UART_Init(&s_uart) == HAL_OK) ? 0 : -1;
}

int bsl_uart_write(const char *buf, int len)
{
    if (buf == NULL || len <= 0) {
        return 0;
    }
    /* HAL_MAX_DELAY：轮询发送不依赖 HAL_GetTick（本工程 SysTick 归 FreeRTOS）。 */
    (void)HAL_UART_Transmit(&s_uart, (const uint8_t *)buf, (uint16_t)len, HAL_MAX_DELAY);
    return len;
}

void bsl_uart_puts(const char *s)
{
    if (s != NULL) {
        (void)bsl_uart_write(s, (int)strlen(s));
    }
}
