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

/* ---------------------------------------------------------------- 调试注入 */

/** 注入字放在 **CCM RAM**（0x10000000，本工程不用它做数据区），软复位不清零，
 *  也不在栈/堆/bss 里，所以可以"先写、再复位"，用来验证"启动早期就崩"这条路径。
 *
 *  [0x1000FFF0] panic 计数：非 0 就让本次启动在"报启动成功"之前 panic，并把计数减 1。
 *               因为不清零，写 3 就能让连续三次启动都崩，btry 才能累到回滚阈值。
 *  [0x1000FFF4] 故障码：非 0 就置 LED 故障（红闪 + 滴滴 + 响到 IWDG 复位），置完清零。 */
#define APP_FAULT_INJECT_PANIC_ADDR  0x1000FFF0UL
#define APP_FAULT_INJECT_LED_ADDR    0x1000FFF4UL

/** 读注入字（调试器写、固件清）。 */
uint32_t app_fault_inject_peek(void);

/** 执行注入动作并清零；无注入时立即返回。main 早期与灯语任务各调一次。 */
void app_fault_test_poll(void);

#endif /* APP_FAULT_H */
