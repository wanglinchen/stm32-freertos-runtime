/**
 * @file    app_main.c
 * @brief   runtime 应用入口：起板级、起内核、挂两个任务、开调度器。
 *
 * 灯语（docs/reqs/led-indicator.md REQ-LED-001 v1.4，runtime 段）：
 *   - 正常：**绿灯 1 Hz 闪烁**（半周期 500 ms），蓝灯灭、红灯灭；
 *   - 异常：`app_led_fault_set()` 置位后**红灯 1 Hz 闪烁**，绿灯灭、蓝灯灭，
 *     串口打一条故障日志；清除后自动回到绿灯 1 Hz；
 *   - 蜂鸣器全程静音（R-LED-07/R-LED-16：runtime 阶段不鸣叫）。
 *
 * 任务划分（当前只有两个，后续业务按同样方式 `osl_task_create` 挂进来）：
 *   1. led   —— 灯语表演，20 ms 轮询一次故障标志，保证故障响应 <100 ms；
 *   2. hb    —— 串口心跳，1 s 一行，用于现场区分"活着"与"挂死"（R-LED-10）。
 */
#include "bsl_board.h"
#include "bsl_beep.h"
#include "bsl_wdt.h"
#include "bsl_led.h"
#include "bsl_ota.h"
#include "osl_kernel.h"
#include "app_fault.h"
#include "app_panic.h"

#define APP_NAME                "runtime"
#define APP_VERSION             "1.1"

#define APP_BLINK_HALF_MS       500U    /* 1 Hz：半周期 500 ms */
#define APP_LED_POLL_MS         20U     /* 故障标志轮询周期 */
#define APP_HEARTBEAT_MS        1000U

/* 栈要 >= configMINIMAL_STACK_SIZE(256 字) * 4 = 1 KB，osl_task_create 会拒掉更小的值。
 * LED 任务里还要走一次 vsnprintf 打故障日志，1.5 KB 留出余量。 */
#define APP_LED_TASK_STACK      1536U
#define APP_HB_TASK_STACK       1024U   /* 心跳走 vsnprintf(128 B)，栈要给足 */

/* ------------------------------------------------------------------ 灯语 */
static void app_led_task(void *arg)
{
    (void)arg;

    bsl_led_off(BSL_LED_BLUE);
    bsl_led_off(BSL_LED_RED);
    bsl_led_on(BSL_LED_GREEN);

    uint32_t last_toggle = osl_uptime_ms();
    int      last_fault  = 0;

    for (;;) {
        /* 调试注入：只有调试器写过 g_app_fault_inject 才会走到动作分支 */
        app_fault_test_poll();

        const uint32_t now   = osl_uptime_ms();
        const int      fault = app_led_fault_active();

        if (fault != last_fault) {
            /* 故障状态切换：先把"另一个颜色的灯"彻底熄掉，避免红绿同时亮。 */
            last_fault = fault;
            last_toggle = now;
            if (fault) {
                bsl_led_off(BSL_LED_GREEN);
                bsl_led_on(BSL_LED_RED);
                /* v1.10：故障"滴滴滴"1 Hz，一直响到 IWDG 到点复位
                 * （与 boot 同一逻辑；30 s 上限只作为 IWDG 失效时的兜底） */
                bsl_beep_arm(now);
                bsl_log_error("runtime fault: code=0x%08lx, red led 1 Hz, beeping until wdt reset",
                              (unsigned long)app_led_fault_code());
                bsl_wdt_start_fault();
            } else {
                bsl_led_off(BSL_LED_RED);
                bsl_led_on(BSL_LED_GREEN);
                bsl_beep_set(0);
                bsl_log_warn("runtime fault cleared, green led 1 Hz");
            }
        } else if ((uint32_t)(now - last_toggle) >= APP_BLINK_HALF_MS) {
            last_toggle = now;
            bsl_led_toggle(fault ? BSL_LED_RED : BSL_LED_GREEN);
        }

        /* 故障态驱动 1 Hz 蜂鸣（非阻塞；复位由 IWDG 负责，静音兜底 30 s） */
        bsl_beep_alert_poll(now);

        osl_delay_ms(APP_LED_POLL_MS);
    }
}

/* ------------------------------------------------------------------ 心跳 */
static void app_heartbeat_task(void *arg)
{
    (void)arg;

    uint32_t beat = 0U;

    for (;;) {
        osl_delay_ms(APP_HEARTBEAT_MS);
        beat++;
        if (app_led_fault_active()) {
            bsl_log_warn("[%s] heartbeat %lu, uptime %lu ms, FAULT 0x%08lx",
                         APP_NAME, (unsigned long)beat, (unsigned long)osl_uptime_ms(),
                         (unsigned long)app_led_fault_code());
        } else {
            bsl_log_info("[%s] heartbeat %lu, uptime %lu ms, ok",
                         APP_NAME, (unsigned long)beat, (unsigned long)osl_uptime_ms());
        }
    }
}

/* ------------------------------------------------------------------ 入口 */
int main(void)
{
    /* 1. 板级：时钟、灯、串口（日志写口），失败时还没有日志可用，让红灯快闪待人看。 */
    if (bsl_board_init() != 0) {
        bsl_board_fatal_blink();
    }

    bsl_log_info("[%s] v%s booting: hal+bsl ready, sysclk=%lu Hz",
                 APP_NAME, APP_VERSION, (unsigned long)SystemCoreClock);

    /* 崩溃现场外送：让 osl_panic 的弱钩子换成写 EEPROM 的强实现 */
    app_panic_init();

    /* 1.05 调试注入：若 SRAM 顶端留着 PANIC 魔数，就在"报启动成功"之前崩掉，
     * 用来验证"启动早期崩溃 → btry 不被清零 → 三次后回滚"这条链。 */
    app_fault_test_poll();

    /* 1.1 报告"本次启动成功"：清零 boot 记下的尝试次数。
     * 这一步必须在业务/内核初始化之后、进主循环之前——太早会把"内核起不来"
     * 也算成功，太晚则 boot 已经把它当成失败。放在 osl_init() 通过之后。 */
    bsl_ota_meta_t ota;
    if (bsl_ota_meta_load(&ota) == 0) {
        bsl_log_info("ota meta: slot=%c attempt=%u seq=%u",
                     ota.slot ? 'B' : 'A', (unsigned)ota.btry, (unsigned)ota.seq);
    } else {
        bsl_log_warn("ota meta: unavailable (EEPROM missing or blank)");
    }

    /* 2. 内核：只做内核自检，不启动调度器。 */
    const osl_status_t st = osl_init();
    if (st != OSL_OK) {
        bsl_log_error("osl_init failed: %s", osl_status_str(st));
        for (;;) { }
    }

    /* 2.1 内核活了才敢说"这次启动成功"，清掉 boot 记下的尝试次数。
     * 顺序反了的话，内核起不来的镜像也会被当成好镜像，A/B 回滚就永远不触发。 */
    const int ok = bsl_ota_mark_boot_ok();
    if (ok != 0) {
        bsl_log_warn("ota meta: clear btry failed (%d), boot may roll back next time", ok);
    } else {
        bsl_log_info("ota meta: boot ok, attempt counter cleared");
    }

    /* 3. 任务：创建失败按"启动失败"处理，不带着残废的任务集跑。 */
    if (osl_task_create("led", app_led_task, NULL,
                        OSL_PRIO_NORMAL, APP_LED_TASK_STACK, NULL) != OSL_OK) {
        bsl_log_error("create led task failed");
        for (;;) { }
    }
    if (osl_task_create("hb", app_heartbeat_task, NULL,
                        OSL_PRIO_LOW, APP_HB_TASK_STACK, NULL) != OSL_OK) {
        bsl_log_error("create hb task failed");
        for (;;) { }
    }

    bsl_log_info("[%s] tasks ready, starting scheduler", APP_NAME);
    osl_start();

    /* osl_start() 正常不返回；返回说明内核已异常，走到这里只能停机。 */
    bsl_log_error("[%s] scheduler returned unexpectedly", APP_NAME);
    for (;;) { }
}
