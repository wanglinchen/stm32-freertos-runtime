/**
 * @file    app_fault.c
 * @brief   故障码的存放与查询（只存一个最新的故障码）。
 */
#include "app_fault.h"

#include "osl_panic.h"

static volatile uint32_t s_fault_code;

void app_led_fault_set(uint32_t code)
{
    s_fault_code = code;
}

void app_led_fault_clear(void)
{
    s_fault_code = 0U;
}

uint32_t app_led_fault_code(void)
{
    return s_fault_code;
}

int app_led_fault_active(void)
{
    return (s_fault_code != 0U) ? 1 : 0;
}

/* 调试注入点：只被调试器写，正常运行两格都恒为 0。
 * 放 CCM 而不是 .bss：复位后不清零，才能"先写、再复位"制造启动期崩溃。 */
static volatile uint32_t *const s_inject_panic = (volatile uint32_t *)APP_FAULT_INJECT_PANIC_ADDR;
static volatile uint32_t *const s_inject_led   = (volatile uint32_t *)APP_FAULT_INJECT_LED_ADDR;

uint32_t app_fault_inject_peek(void)
{
    return *s_inject_panic;
}

void app_fault_test_poll(void)
{
    const uint32_t led = *s_inject_led;

    if (led != 0U) {
        *s_inject_led = 0U;
        app_led_fault_set(led);
    }

    const uint32_t n = *s_inject_panic;

    if (n != 0U) {
        *s_inject_panic = n - 1U;      /* 减一：写 3 就是连续三次启动都崩 */
        osl_panic("fault injection: panic path");
    }
}
