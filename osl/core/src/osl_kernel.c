/**
 * @file    osl_kernel.c
 * @brief   OSAL 实现：把 FreeRTOS V11 的接口收敛成 osl_* 语义。
 *
 * 约定：
 *   - 本文件是唯一允许 include FreeRTOS 头的 OSL 源文件（除 vendor 原样代码）；
 *   - 任务入口统一经过 osl_task_trampoline，保证“入口返回”能被 panic 抓住，
 *     不会悄悄触发 FreeRTOS 的 prvTaskExitError 死循环；
 *   - 临界区用 BASEPRI 保存/恢复，天然支持嵌套，且不抬高内核 tick 的关中断时长。
 */
#include "FreeRTOS.h"
#include "task.h"

#include "osl_kernel.h"
#include "osl_log.h"
#include "osl_panic.h"

/* 本目标的 MCU 是 Cortex-M4F，直接用 BASEPRI 做临界区开关。 */
static inline uint32_t osl_basepri_get(void)
{
    uint32_t value;
    __asm volatile ("mrs %0, basepri" : "=r" (value));
    return value;
}

static inline void osl_basepri_set(uint32_t value)
{
    __asm volatile ("msr basepri, %0" : : "r" (value) : "memory");
}

typedef struct {
    osl_task_entry_t entry;
    void *arg;
    const char *name;
} osl_task_ctx_t;

/* 每个任务的上下文跟任务同生命周期：动态任务用堆上的小结构，静态任务用调用者给的槽位。
 * 为控制复杂度，这里只支持动态任务（configSUPPORT_DYNAMIC_ALLOCATION=1），
 * 上下文随任务一起从 FreeRTOS 堆分配，任务删除后不会回收（最小 runtime 不删任务）。   */
static void osl_task_trampoline(void *param)
{
    osl_task_ctx_t *ctx = (osl_task_ctx_t *)param;

    if ((ctx == NULL) || (ctx->entry == NULL)) {
        osl_panic("osl: null task context");
    }

    ctx->entry(ctx->arg);

    /* 走到这里说明业务入口 return 了：按规范这是错误，必须显式暴露。 */
    osl_panic("osl: task entry returned");
}

osl_status_t osl_init(void)
{
    /* 配置自检：这些值错了，后面很难查。 */
    if (configTICK_RATE_HZ == 0) {
        return OSL_ERROR;
    }
    if (configMAX_PRIORITIES <= OSL_PRIO_REALTIME) {
        return OSL_ERR_PARAM;
    }

    OSL_LOG_INFO(OSL_LOG_SUB_CORE, "kernel: FreeRTOS V11.1.0 (CM4F port)\r\n");
    {
        char line[96];
        /* 手工拼一行关键参数，避免引入 printf（nano.specs 下也省栈）。 */
        unsigned int pos = 0;
        const char *head = "kernel: tick=";
        while (head[pos] != '\0') { line[pos] = head[pos]; pos++; }

        unsigned int hz = (unsigned int)configTICK_RATE_HZ;
        char digits[8];
        unsigned int n = 0;
        do { digits[n++] = (char)('0' + (hz % 10U)); hz /= 10U; } while (hz != (unsigned int)0);
        while (n > 0U) { line[pos++] = digits[--n]; }

        const char *tail = "Hz heap=32768B\r\n";
        unsigned int t = 0;
        while (tail[t] != '\0') { line[pos++] = tail[t]; t++; }
        line[pos] = '\0';
        OSL_LOG_INFO(OSL_LOG_SUB_CORE, line);
    }

    return OSL_OK;
}

osl_status_t osl_task_create(const char *name,
                             osl_task_entry_t entry,
                             void *arg,
                             uint8_t prio,
                             uint32_t stack_bytes,
                             osl_task_t *out)
{
    if ((entry == NULL) || (stack_bytes < (4U * (uint32_t)configMINIMAL_STACK_SIZE))) {
        return OSL_ERR_PARAM;
    }
    if ((prio < OSL_PRIO_LOW) || (prio > OSL_PRIO_REALTIME) || (prio >= configMAX_PRIORITIES)) {
        return OSL_ERR_PARAM;
    }

    osl_task_ctx_t *ctx = (osl_task_ctx_t *)pvPortMalloc(sizeof(osl_task_ctx_t));
    if (ctx == NULL) {
        return OSL_ERR_NOMEM;
    }
    ctx->entry = entry;
    ctx->arg = arg;
    ctx->name = (name != NULL) ? name : "task";

    TaskHandle_t handle = NULL;
    /* 栈深度单位是“字”，向上取整到 4 字节。 */
    const configSTACK_DEPTH_TYPE depth = (configSTACK_DEPTH_TYPE)((stack_bytes + 3U) / 4U);

    if (xTaskCreate(osl_task_trampoline, ctx->name, depth, ctx, (UBaseType_t)prio, &handle) != pdPASS) {
        vPortFree(ctx);
        return OSL_ERR_NOMEM;
    }

    if (out != NULL) {
        *out = (osl_task_t)handle;
    }
    return OSL_OK;
}

void osl_start(void)
{
    OSL_LOG_INFO(OSL_LOG_SUB_CORE, "kernel: starting scheduler\r\n");
    vTaskStartScheduler();

    /* 调度器返回只有一种可能：空闲任务/定时器任务创建失败或堆不足。 */
    osl_panic("osl: scheduler returned");
}

void osl_yield(void)
{
    taskYIELD();
}

void osl_delay_ms(uint32_t ms)
{
    if (ms == 0U) {
        taskYIELD();
        return;
    }

    TickType_t ticks = pdMS_TO_TICKS(ms);
    if (ticks == 0U) {
        /* 小于一个 tick 的延时退化成让出 CPU，语义上仍是“至少让一次”。 */
        ticks = 1U;
    }
    vTaskDelay(ticks);
}

uint32_t osl_uptime_ms(void)
{
    return (uint32_t)(xTaskGetTickCount() * (TickType_t)portTICK_PERIOD_MS);
}

uint32_t osl_enter_critical(void)
{
    const uint32_t saved = osl_basepri_get();
    osl_basepri_set((uint32_t)configMAX_SYSCALL_INTERRUPT_PRIORITY);
    return saved;
}

void osl_exit_critical(uint32_t state)
{
    osl_basepri_set(state);
}

const char *osl_status_str(osl_status_t status)
{
    switch (status) {
    case OSL_OK:          return "OK";
    case OSL_ERROR:       return "ERROR";
    case OSL_ERR_PARAM:   return "PARAM";
    case OSL_ERR_NOMEM:   return "NOMEM";
    case OSL_ERR_TIMEOUT: return "TIMEOUT";
    case OSL_ERR_STATE:   return "STATE";
    default:              return "UNKNOWN";
    }
}
