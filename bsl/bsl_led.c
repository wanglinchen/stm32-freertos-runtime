#include "bsl_led.h"
#include "bsl_board.h"
#include "hal_gpio.h"

typedef struct {
    gpio_regs_t *port;
    unsigned     pin;
} led_map_t;

static const led_map_t s_leds[BSL_LED_COUNT] = {
    [BSL_LED_BLUE]  = { BSL_LED_BLUE_PORT,  BSL_LED_BLUE_PIN  },
    [BSL_LED_GREEN] = { BSL_LED_GREEN_PORT, BSL_LED_GREEN_PIN },
};

void bsl_led_init(void)
{
    for (unsigned i = 0; i < BSL_LED_COUNT; i++) {
        hal_gpio_config(s_leds[i].port, s_leds[i].pin,
                        GPIO_MODE_OUTPUT, GPIO_OTYPE_PP, GPIO_SPEED_LOW, GPIO_PULL_NONE);
    }
    bsl_led_all_off();
}

void bsl_led_on(bsl_led_t led)
{
    if (led >= BSL_LED_COUNT) {
        return;
    }
    hal_gpio_write(s_leds[led].port, s_leds[led].pin, BSL_LED_ACTIVE_HIGH ? 1 : 0);
}

void bsl_led_off(bsl_led_t led)
{
    if (led >= BSL_LED_COUNT) {
        return;
    }
    hal_gpio_write(s_leds[led].port, s_leds[led].pin, BSL_LED_ACTIVE_HIGH ? 0 : 1);
}

void bsl_led_toggle(bsl_led_t led)
{
    if (led >= BSL_LED_COUNT) {
        return;
    }
    hal_gpio_toggle(s_leds[led].port, s_leds[led].pin);
}

void bsl_led_all_off(void)
{
    for (unsigned i = 0; i < BSL_LED_COUNT; i++) {
        bsl_led_off((bsl_led_t)i);
    }
}
