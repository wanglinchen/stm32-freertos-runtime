/**
 * @file    bsl_beep.h
 * @brief   蜂鸣器（runtime 侧故障提示）。与 boot/bsl/bsl_buzzer.h 同一套语义。
 *
 * 硬件：PI11 经 Q2 驱动有源蜂鸣器，高电平响（原理图底板第 10 页）。
 * 约束（v1.9）：任何情况下都不得长鸣，故障只"滴滴滴"最多 30 s 后静音。
 *
 * v1.5 灯语：故障时黄灯 1 Hz 闪 + 蜂鸣同频，节奏由 apl 用"相位"驱动 ——
 * 灯和声都从同一个相位算出来，才不会各闪各的。此时用 bsl_beep_set() 直驱；
 * arm/alert_poll 这套自立节拍仍然保留给"只响灯不管"的旧调用点。
 */
#ifndef BSL_BEEP_H
#define BSL_BEEP_H

#include <stdint.h>

#define BSL_BEEP_ON_MS      100U     /* 每声鸣响 */
#define BSL_BEEP_PERIOD_MS  1000U    /* 1 Hz 节拍 */
#define BSL_BEEP_MAX_MS     30000U   /* 故障报警最长鸣叫时间 */

/** 配成输出并静音（先写静音电平再切输出，避免上电瞬间长鸣）。 */
void bsl_beep_init(void);

/** 静态开关；正常流程只用来确认静音。 */
void bsl_beep_set(int on);

/** 故障出现时调用一次：重新开始一轮限时鸣叫。 */
void bsl_beep_arm(uint32_t now_ms);

/**
 * @brief 故障驻留环里反复调用：第一声立即响，之后 1 Hz、100 ms/声，
 *        满 BSL_BEEP_MAX_MS 后自动静音且不再响（直到下一次 arm）。
 */
void bsl_beep_alert_poll(uint32_t now_ms);

#endif /* BSL_BEEP_H */
