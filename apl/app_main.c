/**
 * @file    app_main.c
 * @brief   runtime 应用入口（最小可验证版本）。
 *
 * 行为约定（与 bootloader 的指示灯语义衔接，见 docs/requirements/led-indicator.md REQ-LED-001 v1.2）：
 *   1. runtime 接管后立即进入运行态：**绿灯 1 Hz 闪烁**（半周期 500 ms），
 *      与 boot 跳转前的“绿灯常亮 300 ms”形成明确切换，肉眼可确认跳转成功；
 *   2. 蓝灯保持灭；
 *   3. 串口 115200 每秒打印一行心跳 —— 可与 boot 的日志区分（前缀 [app]）。
 *
 * 后续真实业务逻辑从这里扩展；osl / fml 目前是预留分层。
 */
#include "bsl_board.h"
#include "bsl_led.h"
#include "hal_time.h"
#include "hal_uart.h"

#define APP_NAME            "runtime"
#define APP_VERSION         "1.0"
#define APP_BLINK_HALF_MS   500U    /* 1 Hz：半周期 500 ms */
#define APP_HEARTBEAT_MS    1000U   /* 串口心跳周期 */

int main(void)
{
    bsl_board_init();

    hal_uart_puts("\n[app] " APP_NAME " v" APP_VERSION " started\n");
    hal_uart_puts("[app] vtor = ");
    hal_uart_puthex(SCB_VTOR);
    hal_uart_puts("\n");

    /* 进入运行态：蓝灯灭，绿灯起始点亮后按 1 Hz 翻转 */
    bsl_led_off(BSL_LED_BLUE);
    bsl_led_on(BSL_LED_GREEN);
    hal_uart_puts("[app] entering main loop (green 1 Hz)\n");

    uint32_t last_blink = hal_time_ms();
    uint32_t last_hb = last_blink;
    uint32_t hb = 0;

    for (;;) {
        const uint32_t now = hal_time_ms();

        if ((uint32_t)(now - last_blink) >= APP_BLINK_HALF_MS) {
            last_blink = now;
            bsl_led_toggle(BSL_LED_GREEN);
        }

        if ((uint32_t)(now - last_hb) >= APP_HEARTBEAT_MS) {
            last_hb = now;
            hal_uart_puts("[app] heartbeat ");
            hal_uart_putu(++hb);
            hal_uart_puts(" t=");
            hal_uart_putu(now);
            hal_uart_puts("ms\n");
        }
    }
}
