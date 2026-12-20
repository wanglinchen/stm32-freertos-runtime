/**
 * @file    osl_panic.c
 * @brief   panic / 断言 / Cortex-M4 异常处理 与 FreeRTOS 钩子。
 *
 * 为什么都放在 osl/panic 而不是 bsl：
 *   - 断言来自内核（configASSERT）和 OSL 自身，属于 OS 层责任；
 *   - 异常处理器必须在最早阶段可用，不能依赖 bsl 的业务初始化；
 *   - 灯语（红灯）由 bsl 在正常流程里驱动，panic 阶段不再改灯，避免
 *     “红灯亮=业务异常”和“红灯亮=已 panic”两种语义互相污染。
 *
 * 输出走 hal_log 的写口：bsl 注册串口 writer 之后可见，未注册时静默死循环。
 */
#include "FreeRTOS.h"
#include "task.h"

#include "stm32f4xx.h"   /* 设备头：__FPU_PRESENT / IRQn_Type / SCB 一并带入 */

#include "osl_panic.h"
#include "osl_log.h"

/* ------------------------------------------------------------------ 小工具 */

typedef struct {
    char buf[96];
    unsigned int len;
} osl_line_t;

static void line_reset(osl_line_t *line, const char *head)
{
    line->len = 0;
    while ((*head != '\0') && (line->len < (sizeof(line->buf) - 1U))) {
        line->buf[line->len++] = *head++;
    }
}

static void line_str(osl_line_t *line, const char *s)
{
    while ((*s != '\0') && (line->len < (sizeof(line->buf) - 1U))) {
        line->buf[line->len++] = *s++;
    }
}

static void line_hex(osl_line_t *line, uint32_t value)
{
    static const char digits[] = "0123456789abcdef";
    line_str(line, "0x");
    for (int shift = 28; shift >= 0; shift -= 4) {
        if (line->len < (sizeof(line->buf) - 1U)) {
            line->buf[line->len++] = digits[(value >> (uint32_t)shift) & 0xFU];
        }
    }
}

static void line_dec(osl_line_t *line, uint32_t value)
{
    char tmp[10];
    unsigned int n = 0;

    do {
        tmp[n++] = (char)('0' + (value % 10U));
        value /= 10U;
    } while (value != 0U);

    while (n > 0U) {
        if (line->len < (sizeof(line->buf) - 1U)) {
            line->buf[line->len++] = tmp[--n];
        } else {
            n = 0;
        }
    }
}

static void line_flush(osl_line_t *line, const char *crlf)
{
    line_str(line, crlf);
    line->buf[line->len] = '\0';
    HAL_LOG_CRITICAL(OSL_LOG_SUB_PANIC, line->buf);
}

static void osl_halt(void) __attribute__((noreturn));
static void osl_halt(void)
{
    __disable_irq();
    for (;;) {
        __NOP();
    }
}

/* 默认空实现：没人覆盖时行为与以前完全一致（只打印 + 停机）。 */
__attribute__((weak)) void osl_panic_hook(uint32_t kind, uint32_t pc,
                                         uint32_t lr, uint32_t sp)
{
    (void)kind;
    (void)pc;
    (void)lr;
    (void)sp;
}

/** 打印 head+reason 后交给钩子，最后停机。 */
static void panic_stop(uint32_t kind, const char *head, const char *reason) __attribute__((noreturn));
static void panic_stop(uint32_t kind, const char *head, const char *reason)
{
    osl_line_t line;

    __disable_irq();

    line_reset(&line, head);
    line_str(&line, (reason != 0) ? reason : "(null)");
    line_flush(&line, "\r\n");

    /* 钩子必须最后调用：它可能要操作 EEPROM（毫秒级忙等），
     * 但绝不能抢在日志之前，否则串口上看不到崩溃原因。 */
    osl_panic_hook(kind, (uint32_t)(uintptr_t)__builtin_return_address(0), 0U, 0U);
    osl_halt();
}

/* ------------------------------------------------------------------ panic */

void osl_panic(const char *reason)
{
    panic_stop(OSL_PANIC_KIND_PANIC, "PANIC: ", reason);
}

void osl_panic_assert(const char *file, int line_no, const char *expr)
{
    osl_line_t line;
    __disable_irq();

    line_reset(&line, "ASSERT FAILED: ");
    line_str(&line, (expr != NULL) ? expr : "(null)");
    line_str(&line, " @ ");
    line_str(&line, (file != NULL) ? file : "(unknown)");
    line_str(&line, ":");
    line_dec(&line, (line_no < 0) ? 0U : (uint32_t)line_no);
    line_flush(&line, "\r\n");

    /* pc 放 return address，行号已经在日志里；记录里只要够定位到"哪个断言" */
    osl_panic_hook(OSL_PANIC_KIND_ASSERT, (uint32_t)(uintptr_t)__builtin_return_address(0), 0U, 0U);
    osl_halt();
}

void osl_panic_fault(uint32_t kind, uint32_t *frame)
{
    static const char *const names[] = { "HardFault", "MemManage", "BusFault", "UsageFault" };
    const char *name = (kind < 4U) ? names[kind] : "Fault";
    osl_line_t line;

    __disable_irq();

    line_reset(&line, "FAULT ");
    line_str(&line, name);
    line_flush(&line, "\r\n");

    /* CFSR/HFSR/MMFAR/BFAR：区分“取指/数据访问/未对齐/除零/FPU”几类根因。 */
    line_reset(&line, "  CFSR=");
    line_hex(&line, SCB->CFSR);
    line_str(&line, " HFSR=");
    line_hex(&line, SCB->HFSR);
    line_flush(&line, "\r\n");

    line_reset(&line, "  MMFAR=");
    line_hex(&line, SCB->MMFAR);
    line_str(&line, " BFAR=");
    line_hex(&line, SCB->BFAR);
    line_flush(&line, "\r\n");

    if (frame != NULL) {
        line_reset(&line, "  R0=");
        line_hex(&line, frame[0]);
        line_str(&line, " R1=");
        line_hex(&line, frame[1]);
        line_str(&line, " R2=");
        line_hex(&line, frame[2]);
        line_flush(&line, "\r\n");

        line_reset(&line, "  R3=");
        line_hex(&line, frame[3]);
        line_str(&line, " R12=");
        line_hex(&line, frame[4]);
        line_str(&line, " LR=");
        line_hex(&line, frame[5]);
        line_flush(&line, "\r\n");

        line_reset(&line, "  PC=");
        line_hex(&line, frame[6]);
        line_str(&line, " xPSR=");
        line_hex(&line, frame[7]);
        line_flush(&line, "\r\n");
    }

    /* 现场外送：kind 直接沿用 0..3，与 boot 侧翻译表对齐 */
    osl_panic_hook(kind,
                   (frame != NULL) ? frame[6] : 0U,
                   (frame != NULL) ? frame[5] : 0U,
                   (uint32_t)(uintptr_t)frame);
    osl_halt();
}

/* -------------------------------------------------------------- 异常入口
 * naked + 手写汇编：进 C 之前先把 MSP/PSP 里的压栈帧取出来，避免编译器
 * 在函数序言里破坏现场。交付时用 addr2line 把 PC 还原成源码行：
 *   arm-none-eabi-addr2line -e runtime.elf -f -C <PC>
 */

__attribute__((naked)) void HardFault_Handler(void)
{
    __asm volatile (
        "movs r0, #0            \n"
        "tst  lr, #4            \n"
        "ite  eq                \n"
        "mrseq r1, msp          \n"
        "mrsne r1, psp          \n"
        "b    osl_panic_fault   \n"
    );
}

__attribute__((naked)) void MemManage_Handler(void)
{
    __asm volatile (
        "movs r0, #1            \n"
        "tst  lr, #4            \n"
        "ite  eq                \n"
        "mrseq r1, msp          \n"
        "mrsne r1, psp          \n"
        "b    osl_panic_fault   \n"
    );
}

__attribute__((naked)) void BusFault_Handler(void)
{
    __asm volatile (
        "movs r0, #2            \n"
        "tst  lr, #4            \n"
        "ite  eq                \n"
        "mrseq r1, msp          \n"
        "mrsne r1, psp          \n"
        "b    osl_panic_fault   \n"
    );
}

__attribute__((naked)) void UsageFault_Handler(void)
{
    __asm volatile (
        "movs r0, #3            \n"
        "tst  lr, #4            \n"
        "ite  eq                \n"
        "mrseq r1, msp          \n"
        "mrsne r1, psp          \n"
        "b    osl_panic_fault   \n"
    );
}

/* ------------------------------------------------------------ 未接线中断
 * 启动文件的 Default_Handler 统一跳到 UnhandledIRQ_Handler，这里读 IPSR 报异常号。
 * 表中编号 = 16 + IRQn；能报出具体号就能立刻定位是哪个外设忘了写处理函数。
 */
void UnhandledIRQ_Handler(void)
{
    osl_line_t line;
    uint32_t ipsr = 0;

    __disable_irq();
    __asm volatile ("mrs %0, ipsr" : "=r" (ipsr));

    line_reset(&line, "UNHANDLED IRQ #");
    line_dec(&line, ipsr);
    line_flush(&line, "\r\n");

    /* 没有 pc 可给，把 IPSR（异常号）放进 pc 字段：16 起是外设中断号 +16 */
    osl_panic_hook(OSL_PANIC_KIND_IRQ, ipsr, 0U, 0U);
    osl_halt();
}

/* ------------------------------------------------------------ FreeRTOS 钩子 */

void vApplicationStackOverflowHook(TaskHandle_t task, char *task_name)
{
    (void)task;
    panic_stop(OSL_PANIC_KIND_STACK, "PANIC: stack overflow: ",
               (task_name != NULL) ? task_name : "(unnamed)");
}

void vApplicationMallocFailedHook(void)
{
    panic_stop(OSL_PANIC_KIND_HEAP, "PANIC: ", "heap exhausted");
}

/* ------------------------------------------------------------ HAL 断言出口
 * stm32f4xx_hal_conf.h 里 USE_FULL_ASSERT = 1，ST HAL 每个参数检查都会调
 * assert_failed(file, line)。它属于 "OS 层的不可恢复出口"，所以落在 osl/panic，
 * 和 configASSERT 共用同一条打印 + 停机路径（不在这里再调任何 HAL，避免二次失败）。
 */
void assert_failed(uint8_t *file, uint32_t line);

void assert_failed(uint8_t *file, uint32_t line)
{
    osl_panic_assert((file != NULL) ? (const char *)file : "hal", (int)line, "assert_param");
}
