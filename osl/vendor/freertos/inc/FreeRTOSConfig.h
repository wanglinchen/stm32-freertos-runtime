/**
 * @file    FreeRTOSConfig.h
 * @brief   FreeRTOS V11.1.0 在 STM32F429IGT6（Cortex-M4F）上的工程配置。
 *
 * 约束与前提（改动前请先读 runtime/osl/README.md）：
 *   1. 端口为 portable/GCC/ARM_CM4F，**必须**用硬件浮点编译：
 *        -mfpu=fpv4-sp-d16 -mfloat-abi=hard
 *      与软浮点（-mfloat-abi=soft）目标混链会在首次任务切换时触发
 *      UsageFault / HardFault（port.c 按 FPU 上下文出栈）。
 *   2. 本文件不 include 任何 HAL/BSL 头，保持 osl 只依赖 arch（CMSIS）。
 *   3. configASSERT 走 osl 的 panic 通道，串口 writer 未注册时静默驻留。
 */
#ifndef FREERTOS_CONFIG_H
#define FREERTOS_CONFIG_H

#include <stdint.h>

/* SystemCoreClock 由 hal/chip/startup/src/system_stm32f4xx.c 维护（当前 180 MHz）。 */
extern uint32_t SystemCoreClock;
extern void osl_panic_assert(const char *file, int line, const char *expr);

/* ---------------------------------------------------------------- 调度器 */
#define configUSE_PREEMPTION                       1
#define configUSE_PORT_OPTIMISED_TASK_SELECTION    1   /* CM4F：CLZ 指令选下一个任务 */
#define configCPU_CLOCK_HZ                         ( SystemCoreClock )
#define configTICK_RATE_HZ                         ( (TickType_t) 1000 )
#define configMAX_PRIORITIES                       8
#define configMINIMAL_STACK_SIZE                   ( (uint16_t) 256 )   /* 单位：字（1 KB） */
#define configMAX_TASK_NAME_LEN                    16
#define configTICK_TYPE_WIDTH_IN_BITS              TICK_TYPE_WIDTH_32_BITS
#define configIDLE_SHOULD_YIELD                    1
#define configUSE_TIME_SLICING                     1
#define configUSE_TASK_NOTIFICATIONS               1
#define configTASK_NOTIFICATION_ARRAY_ENTRIES      1
#define configQUEUE_REGISTRY_SIZE                  0
#define configUSE_QUEUE_SETS                       0
#define configNUM_THREAD_LOCAL_STORAGE_POINTERS    0
#define configSTACK_DEPTH_TYPE                     uint16_t
#define configMESSAGE_BUFFER_LENGTH_TYPE           size_t
#define configENABLE_BACKWARD_COMPATIBILITY        0

/* ---------------------------------------------------------------- 同步原语 */
#define configUSE_MUTEXES                          1
#define configUSE_RECURSIVE_MUTEXES                1
#define configUSE_COUNTING_SEMAPHORES              1

/* ---------------------------------------------------------------- 内存 */
#define configSUPPORT_STATIC_ALLOCATION            0   /* 只用 heap_4，静态分配的钩子就不必实现 */
#define configSUPPORT_DYNAMIC_ALLOCATION           1
#define configTOTAL_HEAP_SIZE                      ( (size_t) (32 * 1024) )  /* heap_4 */
#define configAPPLICATION_ALLOCATED_HEAP           0

/* ---------------------------------------------------------------- 钩子与诊断 */
#define configUSE_IDLE_HOOK                        0
#define configUSE_TICK_HOOK                        0
#define configUSE_MALLOC_FAILED_HOOK               1
#define configCHECK_FOR_STACK_OVERFLOW             2
#define configUSE_DAEMON_TASK_STARTUP_HOOK         0
#define configGENERATE_RUN_TIME_STATS              0
#define configUSE_TRACE_FACILITY                   0
#define configUSE_STATS_FORMATTING_FUNCTIONS       0

/* ---------------------------------------------------------------- API 裁剪
 * 每个 INCLUDE_ 不写就是 0，会把对应函数整个裁掉（表现是链接期 undefined）。
 * 这里只放开 osl 与业务当前会用的接口，需要新的按需打开，别整块复制默认值。
 */
#define INCLUDE_vTaskDelay                         1   /* osl_delay_ms 依赖 */
#define INCLUDE_xTaskDelayUntil                    1
#define INCLUDE_vTaskDelete                        1
#define INCLUDE_vTaskSuspend                       1
#define INCLUDE_xTaskResumeFromISR                 1
#define INCLUDE_uxTaskGetStackHighWaterMark        1   /* 量栈用量，排查溢出 */
#define INCLUDE_xTaskGetSchedulerState             1
#define INCLUDE_xTaskGetCurrentTaskHandle          1

/* ---------------------------------------------------------------- 协程（不用） */
#define configUSE_CO_ROUTINES                      0
#define configMAX_CO_ROUTINE_PRIORITIES            1

/* ---------------------------------------------------------------- 软件定时器 */
#define configUSE_TIMERS                           1
#define configTIMER_TASK_PRIORITY                  ( configMAX_PRIORITIES - 1 )
#define configTIMER_QUEUE_LENGTH                   8
#define configTIMER_TASK_STACK_DEPTH               ( configMINIMAL_STACK_SIZE * 2 )

/* ---------------------------------------------------------------- 中断优先级
 * STM32F4 用 4 位优先级（NVIC 分组需为 4 位抢占、0 位子优先级）。
 * 凡是调用 FromISR 的中断，优先级数值必须 >= configLIBRARY_MAX_SYSCALL_INTERRUPT_PRIORITY。
 */
#define configPRIO_BITS                                  4
#define configLIBRARY_LOWEST_INTERRUPT_PRIORITY          15
#define configLIBRARY_MAX_SYSCALL_INTERRUPT_PRIORITY     5

#define configKERNEL_INTERRUPT_PRIORITY \
    ( configLIBRARY_LOWEST_INTERRUPT_PRIORITY << ( 8 - configPRIO_BITS ) )
#define configMAX_SYSCALL_INTERRUPT_PRIORITY \
    ( configLIBRARY_MAX_SYSCALL_INTERRUPT_PRIORITY << ( 8 - configPRIO_BITS ) )

/*
 * 端口中断入口映射（Cortex-M4 port 的必需项，漏了等于调度器永远起不来）。
 * port.c 里写的是 vPortSVCHandler / xPortPendSVHandler / xPortSysTickHandler，
 * 启动文件里 weak 出来的向量名才是 SVC_Handler / PendSV_Handler / SysTick_Handler。
 * 不映射的话向量表里占位的仍是 Default_Handler：第一次任务切换进 SVC 就跳
 * UnhandledIRQ_Handler，现象是"打印完 starting scheduler 就停住"。
 */
#define vPortSVCHandler      SVC_Handler
#define xPortPendSVHandler   PendSV_Handler
#define xPortSysTickHandler  SysTick_Handler

/* ---------------------------------------------------------------- 断言 */
#define configASSERT( x )                                                      \
    do {                                                                       \
        if( ( x ) == 0 )                                                       \
        {                                                                      \
            taskDISABLE_INTERRUPTS();                                          \
            osl_panic_assert( __FILE__, __LINE__, #x );                        \
        }                                                                      \
    } while( 0 )

#endif /* FREERTOS_CONFIG_H */
