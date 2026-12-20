/**
 * @file    bsl_wdt.c
 * @brief   runtime 侧 IWDG 故障态启动（直接写寄存器，不依赖 HAL_IWDG）。
 *
 * LSI ≈ 32 kHz，PR=32 → 1 kHz（1 ms/tick），RLR = BSL_WDT_FAULT_MS-1。
 * 写 PR/RLR 后必须等 SR.PVU/RVU 清零，否则设的是旧值。
 */
#include "bsl_wdt.h"
#include "stm32f429xx.h"

void bsl_wdt_start_fault(void)
{
    IWDG->KR = 0xCCCCU;                 /* 启动 */
    IWDG->KR = 0x5555U;                 /* 解锁 PR/RLR */

    IWDG->PR = 4U;                      /* 4 分频 = 1 kHz @32 kHz LSI */
    while ((IWDG->SR & IWDG_SR_PVU) != 0U) {
        /* 等预分频生效 */
    }

    IWDG->RLR = (BSL_WDT_FAULT_MS - 1U);
    while ((IWDG->SR & IWDG_SR_RVU) != 0U) {
        /* 等重装值生效 */
    }

    IWDG->KR = 0xAAAAU;                 /* 装载；此后不再喂，等它溢出 */
}
