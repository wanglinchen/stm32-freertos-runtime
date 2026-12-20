/**
 * @file    bsl_beep.c
 * @brief   蜂鸣器驱动（runtime 侧）：只有 GPIO 开关，不含载波。
 *
 * 有源蜂鸣器自带振荡，PI11 高电平经 Q2 导通即响；软件只能控"响多久"。
 * v1.9 硬约束：故障提示也必须有时限（BSL_BEEP_MAX_MS），禁止永久鸣叫。
 */
#include "bsl_beep.h"
#include "bsl_board.h"

#define BSL_BEEP_PORT   GPIOI
#define BSL_BEEP_PIN    GPIO_PIN_11

static uint32_t s_anchor;   /* 本轮节拍起点 */
static uint32_t s_first;    /* 第一声时间戳（0 = 未武装） */
static int      s_done = 1; /* 1 = 本轮已结束/未开始，保持静音 */

static inline void beep_pin(int on)
{
    HAL_GPIO_WritePin(BSL_BEEP_PORT, BSL_BEEP_PIN,
                      (on != 0) ? GPIO_PIN_SET : GPIO_PIN_RESET);
}

void bsl_beep_init(void)
{
    GPIO_InitTypeDef init = {0};

    /* 先写静音电平，再切成输出：不把"板上 10K 下拉"当固件前提。 */
    beep_pin(0);

    init.Pin   = BSL_BEEP_PIN;
    init.Mode  = GPIO_MODE_OUTPUT_PP;
    init.Pull  = GPIO_NOPULL;
    init.Speed = GPIO_SPEED_FREQ_LOW;
    HAL_GPIO_Init(BSL_BEEP_PORT, &init);

    beep_pin(0);
    s_anchor = 0U;
    s_first  = 0U;
    s_done   = 1;
}

void bsl_beep_set(int on)
{
    beep_pin(on);
    if (!on) {
        s_done = 1;      /* 外部强制静音后，本轮不再自动恢复 */
    }
}

void bsl_beep_arm(uint32_t now_ms)
{
    s_first  = (now_ms != 0U) ? now_ms : 1U;
    s_anchor = now_ms;
    s_done   = 0;
}

void bsl_beep_alert_poll(uint32_t now_ms)
{
    if ((s_done != 0) || (s_first == 0U)) {
        return;          /* 没武装或已结束：一根毛都不动 */
    }
    if ((uint32_t)(now_ms - s_first) >= BSL_BEEP_MAX_MS) {
        beep_pin(0);     /* 到点必须闭嘴：只留红灯与日志 */
        s_done = 1;
        return;
    }
    if ((uint32_t)(now_ms - s_anchor) >= BSL_BEEP_PERIOD_MS) {
        s_anchor += BSL_BEEP_PERIOD_MS;
        if ((uint32_t)(now_ms - s_anchor) >= BSL_BEEP_PERIOD_MS) {
            s_anchor = now_ms;   /* 落后一个周期以上就重新对齐，不补响 */
        }
    }
    beep_pin(((uint32_t)(now_ms - s_anchor) < BSL_BEEP_ON_MS) ? 1 : 0);
}
