/**
 * @file    app_panic.c
 */
#include "app_panic.h"

#include "bsl_board.h"
#include "bsl_i2c.h"
#include "bsl_panic.h"
#include "osl_panic.h"

void app_panic_init(void)
{
    /* 真正干活的是 osl_panic_hook()，由链接期覆盖生效；
     * 这里只是让链接器把本目标文件拉进来（见 app_panic.h 的说明）。 */
}

/* SCB->CFSR/HFSR 在这里读：osl_panic_fault 已经把现场打印出来了，
 * 寄存器还没被复位清掉，读到的是同一份数据。 */
void osl_panic_hook(uint32_t kind, uint32_t pc, uint32_t lr, uint32_t sp)
{
    (void)sp;

    const uint32_t cfsr = SCB->CFSR;
    const uint32_t hfsr = SCB->HFSR;

    /* EEPROM 不在就返回负值——崩溃处理不能因为"记录写不进去"而改变流程 */
    (void)bsl_panic_rec_save((uint8_t)kind, pc, lr, cfsr, hfsr);

#if (APP_PANIC_REBOOT != 0)
    /* 串口最后几行还没移出去时复位会在日志中间截断，等 20 ms 让 FIFO 排空。
     * 用忙等而不是 osl_delay_ms：此刻中断已关，tick 不会前进。 */
    bsl_i2c_busy_ms(20U);
    HAL_NVIC_SystemReset();
#endif
}
