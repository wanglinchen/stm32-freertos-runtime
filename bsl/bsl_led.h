/**
 * @file    bsl_led.h
 * @brief   板载指示灯（蓝 / 绿）逻辑抽象，极性由 BSL_LED_ACTIVE_HIGH 决定。
 */
#ifndef BSL_LED_H
#define BSL_LED_H

typedef enum {
    BSL_LED_BLUE = 0,
    BSL_LED_GREEN = 1,
    BSL_LED_COUNT
} bsl_led_t;

void bsl_led_init(void);
void bsl_led_on(bsl_led_t led);
void bsl_led_off(bsl_led_t led);
void bsl_led_toggle(bsl_led_t led);
void bsl_led_all_off(void);

#endif /* BSL_LED_H */
