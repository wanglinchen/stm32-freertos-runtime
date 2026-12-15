/**
 * @file    app_main.c
 * @brief   runtime 应用入口（最小可验证版本）。
 *
 * 行为约定（与 bootloader 的指示灯语义衔接）：
 *   1. 启动后绿灯常亮 2 s —— 接续 boot 加载完成时的绿灯状态，肉眼可确认跳转成功；
 *   2. 之后绿灯 2 Hz 闪烁  —— 表示应用主循环正在运行；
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
#define APP_GREEN_HOLD_MS   2000U   /* 切换后绿灯常亮时长 */
#define APP_BLINK_HALF_MS   250U    /* 2 Hz：半周期 250 ms */
#define APP_HEARTBEAT_MS    1000U   /* 串口心跳周期 */

int main(void)
{
    bsl_board_init();

    hal_uart_puts("\n[app] " APP_NAME " v" APP_VERSION " started\n");
    hal_uart_puts("[app] vtor = ");
    hal_uart_puthex(SCB_VTOR);
    hal_uart_puts("\n");

    /* 1. 接续 boot 结束时的绿灯 */
    bsl_led_on(BSL_LED_GREEN);
    hal_time_delay_ms(APP_GREEN_HOLD_MS);
    bsl_led_off(BSL_LED_GREEN);
    hal_uart_puts("[app] entering main loop\n");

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
