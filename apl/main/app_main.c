/**
 * @file    app_main.c
 * @brief   runtime 应用入口：起板级、起内核、挂两个任务、开调度器。
 *
 * 灯语（docs/reqs/led-indicator.md REQ-LED-001 v1.5，runtime 段）：
 *   - 正常：**绿灯 1 Hz 闪烁**（半周期 500 ms），蓝灯灭、红灯灭；
 *   - 异常：`app_led_fault_set()` 置位后**黄灯 1 Hz 闪烁**（本板没有黄色灯珠，
 *     黄 = R+G 同亮），绿灯灭、蓝灯灭；蜂鸣器与灯**同频同相**"滴"——每 1 s
 *     周期里灯亮 500 ms，蜂鸣只在灯亮的前 100 ms 响（占空比 10%，不吵）；
 *     清除后自动回到绿灯 1 Hz 并静音。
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
#include "bsl_panic.h"
#include "osl_kernel.h"
#include "app_fault.h"
#include "app_panic.h"

#define APP_NAME                "runtime"
#define APP_VERSION             "1.1"

#define APP_BLINK_HALF_MS       500U    /* 1 Hz：半周期 500 ms */
#define APP_FAULT_PERIOD_MS     1000U   /* 故障灯语周期：与 boot 故障灯语同一节拍 */
#define APP_FAULT_ON_MS         500U    /* 灯亮多久（半周期），蜂鸣只在开头 100 ms */
#define APP_LED_POLL_MS         20U     /* 故障标志轮询周期 / 灯语相位刷新粒度 */
#define APP_HEARTBEAT_MS        1000U
/* 健康确认窗口：跑满这么多拍（= 秒）才算"这次启动成功"，才清 btry。
 * 起来就崩、或者撑不过这个窗口的镜像，每复位一次就多一次尝试，
 * 第 FML_TRY_MAX(3) 次由 boot 换到另一槽。 */
#define APP_HEALTH_BEATS        10U

/* 栈要 >= configMINIMAL_STACK_SIZE(256 字) * 4 = 1 KB，osl_task_create 会拒掉更小的值。
 * LED 任务里还要走一次 vsnprintf 打故障日志，1.5 KB 留出余量。 */
#define APP_LED_TASK_STACK      1536U
#define APP_HB_TASK_STACK       1024U   /* 心跳走 vsnprintf(128 B)，栈要给足 */

/* ------------------------------------------------------------------ 灯语 */
/* 黄灯：本板只有 R/G/B 三颗灯珠，黄 = R+G 同亮。两脚分两次写，肉眼看不出来。 */
static void app_yellow_set(int on)
{
    bsl_led_set(BSL_LED_RED, on);
    bsl_led_set(BSL_LED_GREEN, on);
}

static void app_led_task(void *arg)
{
    (void)arg;

    bsl_led_off(BSL_LED_BLUE);
    bsl_led_off(BSL_LED_RED);
    bsl_led_on(BSL_LED_GREEN);

    uint32_t last_toggle  = osl_uptime_ms();
    uint32_t fault_anchor = last_toggle;
    int      last_fault   = 0;

    for (;;) {
        /* 调试注入：只有调试器写过 g_app_fault_inject 才会走到动作分支 */
        app_fault_test_poll();

        const uint32_t now   = osl_uptime_ms();
        const int      fault = app_led_fault_active();

        if (fault != last_fault) {
            /* 故障状态切换：先把"另一个颜色"彻底熄掉，避免红绿黄三色混着亮。 */
            last_fault   = fault;
            last_toggle  = now;
            fault_anchor = now;
            if (fault) {
                bsl_led_off(BSL_LED_BLUE);
                app_yellow_set(1);
                /* 故障"滴滴滴"1 Hz，一直响到 IWDG 到点复位（与 boot 同一逻辑）；
                 * 节奏由下面 else-if 里的相位驱动，不在这里开节拍
                 * （30 s 上限只作为 IWDG 失效时的兜底，见 BSL_BEEP_MAX_MS） */
                bsl_log_error("runtime fault: code=0x%08lx, yellow led 1 Hz + beep, until wdt reset",
                              (unsigned long)app_led_fault_code());
                bsl_wdt_start_fault();
            } else {
                app_yellow_set(0);
                bsl_led_on(BSL_LED_GREEN);
                bsl_beep_set(0);
                bsl_log_warn("runtime fault cleared, green led 1 Hz");
            }
        } else if (fault) {
            /* 黄灯 1 Hz + 蜂鸣同频同相：灯和声音都由同一个相位算出来，
             * 就不会出现"灯在闪、声在另一拍"。蜂鸣只在灯亮的前 BSL_BEEP_ON_MS。 */
            const uint32_t rel   = (uint32_t)(now - fault_anchor);
            const uint32_t ph    = rel % APP_FAULT_PERIOD_MS;
            const int      light = (ph < APP_FAULT_ON_MS) ? 1 : 0;
            const int      beep  = (light != 0) && (ph < BSL_BEEP_ON_MS) &&
                                   (rel < BSL_BEEP_MAX_MS);

            app_yellow_set(light);
            bsl_beep_set(beep);
        } else if ((uint32_t)(now - last_toggle) >= APP_BLINK_HALF_MS) {
            last_toggle = now;
            bsl_led_toggle(BSL_LED_GREEN);
        }

        osl_delay_ms(APP_LED_POLL_MS);
    }
}

/* ------------------------------------------------------------------ 心跳 */
static void app_heartbeat_task(void *arg)
{
    (void)arg;

    uint32_t beat   = 0U;
    int      health = 0;      /* 0 = 还没做健康确认 */

    for (;;) {
        osl_delay_ms(APP_HEARTBEAT_MS);
        beat++;

        /* 健康确认：跑满 APP_HEALTH_BEATS 秒，内核和两个任务都还在，
         * 才算"这次启动成功"，清掉 boot 记下的尝试次数。
         * 顺序必须"先跑起来、再清零"——启动即清零会让"起来就跑崩"的镜像永远不回滚。 */
        if ((health == 0) && (beat >= APP_HEALTH_BEATS)) {
            health = 1;
            const int rc = bsl_ota_mark_boot_ok();
            if (rc == 0) {
                /* 稳过窗口，说明上一次崩溃现场已经过时了，清掉免得 boot 每次启动都重报。 */
                (void)bsl_panic_rec_clear();
                bsl_log_info("ota meta: healthy after %u s, attempt counter cleared",
                             (unsigned)(APP_HEALTH_BEATS * APP_HEARTBEAT_MS / 1000U));
            } else {
                bsl_log_warn("ota meta: clear btry failed (%d), boot may roll back next time", rc);
            }
        }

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

    /* 1.1 打印本次启动的元数据（slot / boot 记的尝试次数）。
     * 注意这里**不**清零：清零要等健康窗口跑满，见下面的 2.1 与 app_heartbeat_task。 */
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

    /* 2.1 健康确认推迟到心跳任务跑满 APP_HEALTH_BEATS 秒（见 app_heartbeat_task）：
     * "内核算起来了"不等于"这个镜像站得住"。跑不到窗口就崩、或被看门狗打断的固件，
     * btry 保持非零，第 FML_TRY_MAX 次由 boot 回滚到另一槽；能稳过窗口才算这次成功。 */
    bsl_log_info("ota meta: health check armed (%u s before btry is cleared)",
                 (unsigned)(APP_HEALTH_BEATS * APP_HEARTBEAT_MS / 1000U));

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
