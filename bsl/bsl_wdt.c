/**
 * @file    bsl_wdt.c
 * @brief   runtime 侧 IWDG 故障态启动（直接写寄存器，不依赖 HAL_IWDG）。
 *
 * LSI ≈ 32 kHz，PR=4（/64）→ 500 Hz（1 tick = 2 ms），RLR = 3000-1 → 6 s。
 * 写 PR/RLR 后必须等 SR.PVU/RVU 清零，否则设的是旧值。
 *
 * 两个坑（2026-12-21 实测修正，旧代码"6 s"实际只有 3.7 s）：
 *   1) IWDG_PR 是分频**编码**：0=/4、1=/8、2=/16、3=/32、4=/64。
 *      写 4 得到 500 Hz，不是 1 kHz。
 *   2) IWDG_RLR 只有 12 位，上限 4095。按 1 kHz 写 5999 会被截断成 1903，
 *      实际 ≈3.8 s。改成 2 ms/tick、3000 tick 后 6000 ms 才真正装得下。
 */
#include "bsl_wdt.h"
#include "stm32f429xx.h"

#define WDT_PRESC_CODE   4U     /* /64：32 kHz / 64 = 500 Hz */
#define WDT_TICK_MS      2U     /* 1 tick = 2 ms */

_Static_assert((BSL_WDT_FAULT_MS % WDT_TICK_MS) == 0U,
               "BSL_WDT_FAULT_MS must be a multiple of the IWDG tick (2 ms)");
_Static_assert((BSL_WDT_FAULT_MS / WDT_TICK_MS) <= 4096U,
               "IWDG_RLR is 12-bit: timeout/2ms must fit in 4095");

void bsl_wdt_start_fault(void)
{
    IWDG->KR = 0xCCCCU;                 /* 启动 */
    IWDG->KR = 0x5555U;                 /* 解锁 PR/RLR */

    IWDG->PR = WDT_PRESC_CODE;          /* /64 → 500 Hz（1 tick = 2 ms） */
    while ((IWDG->SR & IWDG_SR_PVU) != 0U) {
        /* 等预分频生效 */
    }

    IWDG->RLR = (BSL_WDT_FAULT_MS / WDT_TICK_MS) - 1U;
    while ((IWDG->SR & IWDG_SR_RVU) != 0U) {
        /* 等重装值生效 */
    }

    IWDG->KR = 0xAAAAU;                 /* 装载；此后不再喂，等它溢出 */
}
