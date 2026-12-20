/**
 * @file    osl_panic.h
 * @brief   不可恢复错误的统一出口：断言、内核钩子、Cortex-M 异常都汇到这里。
 *
 * 行为约定：打印一行以 `[OSL][panic]` 开头的现场信息后**关中断死循环**，
 * 不尝试复位、不尝试恢复。现场恢复手段只有两个：按 RESET，或重新烧写。
 *
 * osl_panic_hook()：给上层留的"崩溃现场外送"钩子。
 *   osl 是公共底座，不能反向依赖 bsl/apl，所以这里只定义弱符号；
 *   apl 覆盖它把现场写进 EEPROM（bsl_panic），下次 boot 起来就能打印出来。
 *   钩子在打印之后、死循环之前调用——上层看到的就是完整现场。
 */
#ifndef OSL_PANIC_H
#define OSL_PANIC_H

#include <stdint.h>

/* 崩溃类别：数值与 bsl_panic.h / boot fml_panic.h 保持一致，
 * 这样 EEPROM 里的一条记录在 boot 侧能直接用同一张翻译表。 */
#define OSL_PANIC_KIND_HARDFAULT   0U
#define OSL_PANIC_KIND_MEMMANAGE   1U
#define OSL_PANIC_KIND_BUSFAULT    2U
#define OSL_PANIC_KIND_USAGEFAULT  3U
#define OSL_PANIC_KIND_ASSERT      4U
#define OSL_PANIC_KIND_PANIC       5U
#define OSL_PANIC_KIND_IRQ         6U
#define OSL_PANIC_KIND_STACK       7U
#define OSL_PANIC_KIND_HEAP        8U

/** 通用 panic：reason 必须是常量字符串或长期有效缓冲区（不拷贝）。 */
void osl_panic(const char *reason) __attribute__((noreturn));

/** configASSERT 的落点：打印文件/行号/被否定的表达式。 */
void osl_panic_assert(const char *file, int line, const char *expr) __attribute__((noreturn));

/**
 * 异常入口的统一实现（由 osl_panic.c 里的 naked 处理器调用）。
 * @param kind 0=HardFault 1=MemManage 2=BusFault 3=UsageFault
 * @param frame 异常压栈帧（r0,r1,r2,r3,r12,lr,pc,xpsr）
 */
void osl_panic_fault(uint32_t kind, uint32_t *frame) __attribute__((noreturn));

/**
 * 未实现中断的落点：启动文件的 Default_Handler 把所有未接线的向量都跳到这里，
 * 打印 IPSR（异常号）后驻留。没有它，链接会直接报 undefined reference。
 */
void UnhandledIRQ_Handler(void) __attribute__((noreturn));

/**
 * 崩溃现场外送钩子（弱符号，默认空实现）。
 * @param kind OSL_PANIC_KIND_*
 * @param pc   出错指令地址；无意义时传 0
 * @param lr   链接寄存器
 * @param sp   出错时的栈指针
 * @note 调用时中断已关、调度器已停；实现里不得依赖 tick、动态内存或日志缓冲。
 */
void osl_panic_hook(uint32_t kind, uint32_t pc, uint32_t lr, uint32_t sp);

#endif /* OSL_PANIC_H */
