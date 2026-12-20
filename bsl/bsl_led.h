/**
 * @file    bsl_led.h
 * @brief   板载指示灯（蓝 / 绿 / 红）逻辑抽象，极性由 BSL_LED_ACTIVE_HIGH 决定。
 *
 * 本层只管"这个灯亮/灭/翻"，不含任何灯语（频率、时序）——灯语属于 apl。
 * 红灯按 REQ-LED-001 R-HW-4 只用于异常，bsl 不做限制（它只提供执行机构）。
 */
#ifndef BSL_LED_H
#define BSL_LED_H

typedef enum {
    BSL_LED_BLUE = 0,
    BSL_LED_GREEN = 1,
    BSL_LED_RED = 2,
    BSL_LED_COUNT
} bsl_led_t;

void bsl_led_init(void);
void bsl_led_on(bsl_led_t led);
void bsl_led_off(bsl_led_t led);
/** 按逻辑值开关（on!=0 点亮）；灯语按相位驱动时用它，不必自己分 on/off 两支。 */
void bsl_led_set(bsl_led_t led, int on);
void bsl_led_toggle(bsl_led_t led);
void bsl_led_all_off(void);

#endif /* BSL_LED_H */
