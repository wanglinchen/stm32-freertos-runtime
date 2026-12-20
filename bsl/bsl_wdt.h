/**
 * @file    bsl_wdt.h
 * @brief   runtime 故障态的 IWDG 启动：不喂狗，到点复位结束告警。
 *
 * 与 boot 侧同一逻辑（boot/bsl/bsl_wdt.h）：
 *      故障 → 1 Hz 滴滴滴 → IWDG 到点复位 → 重新启动，再判一遍。
 * 只在故障态启动；正常运行时本工程不启 IWDG（一旦启动无法关闭）。
 */
#ifndef BSL_WDT_H
#define BSL_WDT_H

#include <stdint.h>

/** 故障态看门狗超时：够听到 5~6 声「滴」。 */
#define BSL_WDT_FAULT_MS   6000U

/**
 * @brief 启动 IWDG 且不再刷新，约 BSL_WDT_FAULT_MS 后复位。
 * @note  可重复调用；调用后不要指望还能"撤销"。
 */
void bsl_wdt_start_fault(void);

#endif /* BSL_WDT_H */
