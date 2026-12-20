/**
 * @file    bsl_led.c
 * @brief   三色灯驱动：只做 GPIO 电平，极性统一由 BSL_LED_ACTIVE_HIGH 折算。
 */
#include "bsl_led.h"
#include "bsl_board.h"

typedef struct {
    GPIO_TypeDef *port;
    uint16_t      pin;
} led_map_t;

static const led_map_t s_leds[BSL_LED_COUNT] = {
    [BSL_LED_BLUE]  = { BSL_LED_BLUE_PORT,  BSL_LED_BLUE_PIN  },
    [BSL_LED_GREEN] = { BSL_LED_GREEN_PORT, BSL_LED_GREEN_PIN },
    [BSL_LED_RED]   = { BSL_LED_RED_PORT,   BSL_LED_RED_PIN   },
};

void bsl_led_init(void)
{
    GPIO_InitTypeDef init = {0};

    init.Mode  = GPIO_MODE_OUTPUT_PP;
    init.Pull  = GPIO_NOPULL;
    init.Speed = GPIO_SPEED_FREQ_LOW;

    for (uint32_t i = 0U; i < BSL_LED_COUNT; i++) {
        init.Pin = s_leds[i].pin;
        HAL_GPIO_Init(s_leds[i].port, &init);
    }
    bsl_led_all_off();
}

void bsl_led_on(bsl_led_t led)
{
    if (led >= BSL_LED_COUNT) {
        return;
    }
    HAL_GPIO_WritePin(s_leds[led].port, s_leds[led].pin,
                      (BSL_LED_ACTIVE_HIGH != 0) ? GPIO_PIN_SET : GPIO_PIN_RESET);
}

void bsl_led_off(bsl_led_t led)
{
    if (led >= BSL_LED_COUNT) {
        return;
    }
    HAL_GPIO_WritePin(s_leds[led].port, s_leds[led].pin,
                      (BSL_LED_ACTIVE_HIGH != 0) ? GPIO_PIN_RESET : GPIO_PIN_SET);
}

void bsl_led_set(bsl_led_t led, int on)
{
    if (on != 0) {
        bsl_led_on(led);
    } else {
        bsl_led_off(led);
    }
}

void bsl_led_toggle(bsl_led_t led)
{
    if (led >= BSL_LED_COUNT) {
        return;
    }
    HAL_GPIO_TogglePin(s_leds[led].port, s_leds[led].pin);
}

void bsl_led_all_off(void)
{
    for (uint32_t i = 0U; i < BSL_LED_COUNT; i++) {
        bsl_led_off((bsl_led_t)i);
    }
}
