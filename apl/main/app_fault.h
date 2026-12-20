/**
 * @file    app_fault.h
 * @brief   runtime 侧统一的故障置位/清除接口（REQ-LED-001 v1.4 R-LED-14）。
 *
 * 业务（自检失败、关键任务/外设故障……）只负责调用这里，不直接动灯；
 * 灯语由 app_main.c 的 led 任务按"有故障 -> 红灯 1 Hz、无故障 -> 绿灯 1 Hz"统一表演。
 *
 * 存储的是一个 32 位故障码：0 = 无故障，非 0 = 故障（值本身进日志，便于现场定位）。
 * 读写都是单字对齐的 32 位访问，在 Cortex-M4 上天然原子，因此任务与中断里都可以调用。
 */
#ifndef APP_FAULT_H
#define APP_FAULT_H

#include <stdint.h>

/** 置位故障（code 不能为 0；传 0 等价于清除）。 */
void app_led_fault_set(uint32_t code);

/** 清除故障，灯语回到"绿灯 1 Hz"。 */
void app_led_fault_clear(void);

/** 当前故障码，0 表示正常。 */
uint32_t app_led_fault_code(void);

/** 是否有故障（1/0），供灯语任务判断。 */
int app_led_fault_active(void);

#endif /* APP_FAULT_H */
