/**
 * @file    osl_kernel.h
 * @brief   OS 抽象层（OSL）对外接口：任务、延时、时基、临界区。
 *
 * 设计意图：
 *   - APL/BSL 只依赖本头，不 include 任何 FreeRTOS 头，方便以后换内核；
 *   - 实现当前由 FreeRTOS V11.1.0（vendor/freertos）承载；
 *   - 返回值统一 osl_status_t，错误码可打印成字符串（osl_status_str）。
 *
 * 线程模型：所有 osl_task_create 建立的任务都是抢占式、独立栈；
 * 中断里只能用 *_from_isr 系列（本层暂不封装，直接调用 vendor API 亦可）。
 */
#ifndef OSL_KERNEL_H
#define OSL_KERNEL_H

#include <stdint.h>

/** 统一返回码。 */
typedef enum {
    OSL_OK = 0,
    OSL_ERROR = -1,
    OSL_ERR_PARAM = -2,
    OSL_ERR_NOMEM = -3,
    OSL_ERR_TIMEOUT = -4,
    OSL_ERR_STATE = -5
} osl_status_t;

/** 任务句柄（对上层不透明，内部是 FreeRTOS TaskHandle_t）。 */
typedef void *osl_task_t;

/** 任务入口：arg 为 osl_task_create 传入的用户参数。 */
typedef void (*osl_task_entry_t)(void *arg);

/** 无限等待。 */
#define OSL_WAIT_FOREVER 0xFFFFFFFFU

/**
 * 优先级梯度（映射到 FreeRTOS 数值优先级，数值越大越高）。
 * 业务任务一律用下面四档，避免各自写裸数字后互相压栈。
 */
#define OSL_PRIO_LOW        1U  /* 后台/维护类 */
#define OSL_PRIO_NORMAL     2U  /* 默认业务 */
#define OSL_PRIO_HIGH       3U  /* 实时响应（串口命令、控制环） */
#define OSL_PRIO_REALTIME   4U  /* 仅限极短执行体；会饿死低优先级 */

/**
 * 初始化内核运行环境（不启动调度器）。
 * 只做与内核相关的准备工作和配置自检；外设初始化仍在 bsl_board_init()。
 * @return OSL_OK 表示可继续创建任务。
 */
osl_status_t osl_init(void);

/**
 * 创建任务。
 * @param name        任务名（<= configMAX_TASK_NAME_LEN-1，仅调试用）
 * @param entry       入口函数，禁止返回（返回会走到 panic）
 * @param arg         传给 entry 的参数，可为 NULL
 * @param prio        OSL_PRIO_* 之一
 * @param stack_bytes 栈大小（字节，内部按 4 字节对齐换算成字）
 * @param out         任务句柄输出，可为 NULL
 * @return OSL_OK / OSL_ERR_PARAM / OSL_ERR_NOMEM
 */
osl_status_t osl_task_create(const char *name,
                             osl_task_entry_t entry,
                             void *arg,
                             uint8_t prio,
                             uint32_t stack_bytes,
                             osl_task_t *out);

/**
 * 启动调度器。正常情况下**不返回**；返回即代表内核异常，内部走 panic。
 */
void osl_start(void);

/** 当前任务让出 CPU（同优先级轮转）。 */
void osl_yield(void);

/**
 * 当前任务睡眠 ms 毫秒（按 tick 精度，非忙等）。
 * 只能在任务上下文调用；ms==0 等价 osl_yield()。
 */
void osl_delay_ms(uint32_t ms);

/** 系统启动至今的毫秒数（等于 tick 计数换算）。 */
uint32_t osl_uptime_ms(void);

/**
 * 进入临界区，返回需要交给 osl_exit_critical 的现场值。
 * 支持嵌套：任务里连续 enter 两次要求 exit 两次。临界区内禁止阻塞调用。
 */
uint32_t osl_enter_critical(void);

/** 退出临界区，参数必须是同一次 osl_enter_critical 的返回值。 */
void osl_exit_critical(uint32_t state);

/** 返回码 -> 常量字符串，用于日志。 */
const char *osl_status_str(osl_status_t status);

#endif /* OSL_KERNEL_H */
