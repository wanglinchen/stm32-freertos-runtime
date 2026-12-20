/**
 * @file    app_fault.c
 * @brief   故障码的存放与查询（只存一个最新的故障码）。
 */
#include "app_fault.h"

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
