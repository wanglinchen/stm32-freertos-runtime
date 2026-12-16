/**
 * @file    hal_time.h
 * @brief   SysTick 1 ms 时基：毫秒计数 + 忙等延时。
 */
#ifndef HAL_TIME_H
#define HAL_TIME_H

#include <stdint.h>

void     hal_time_init(uint32_t sysclk_hz);
uint32_t hal_time_ms(void);
void     hal_time_delay_ms(uint32_t ms);

#endif /* HAL_TIME_H */
