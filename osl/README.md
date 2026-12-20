# osl — OS 抽象层（FreeRTOS 载体）

runtime 的分层是 `apl → fml → bsl`，而本目录（以及 `hal`）是**公共底座**：不在竖梯里占一格，任何一层都可以直接调用它，
也可以不调用（boot 镜像就完全不碰 osl）。它自己只向下够 `hal`（借 `hal_log.h` 的等级常量）与 CMSIS 内核头，绝不反向依赖业务。

- `vendor/`：第三方内核源码，**原样保留**，只允许改编译配置，不改代码；
- `core/`：`osl_*` 接口（任务、延时、时基、临界区），业务只用这一份接口；
- `panic/`：断言、Cortex-M4F 异常、FreeRTOS 钩子的统一出口。

## 1. 内核来源与版本

| 项 | 值 |
| --- | --- |
| 上游 | https://github.com/FreeRTOS/FreeRTOS-Kernel |
| 标签 | **V11.1.0** |
| 端口 | `portable/GCC/ARM_CM4F`（Cortex-M4F，硬件浮点） |
| 内存管理 | `portable/MemMang/heap_4.c`（首次适配 + 相邻块合并，带 `xPortGetFreeHeapSize`） |
| 许可 | MIT，见 `vendor/freertos/LICENSE.md`（随源码分发，勿删） |

因为仓库不引入子模块，源码按上游文件逐个拷入，**路径摊平了一层**（`src/` 下不再有 `portable/` 子目录），
对照关系如下，升级内核时按这张表替换即可：

| 本仓库路径 | 上游路径 |
| --- | --- |
| `vendor/freertos/inc/*.h` | `include/*.h`（23 个） |
| `vendor/freertos/inc/portable/GCC/ARM_CM4F/portmacro.h` | 同路径 |
| `vendor/freertos/inc/FreeRTOSConfig.h` | 本工程自建（上游没有） |
| `vendor/freertos/src/tasks.c` | 根目录 `tasks.c` |
| `vendor/freertos/src/list.c` | 根目录 `list.c` |
| `vendor/freertos/src/queue.c` | 根目录 `queue.c` |
| `vendor/freertos/src/timers.c` | 根目录 `timers.c` |
| `vendor/freertos/src/event_groups.c` | 根目录 `event_groups.c` |
| `vendor/freertos/src/stream_buffer.c` | 根目录 `stream_buffer.c` |
| `vendor/freertos/src/port.c` | `portable/GCC/ARM_CM4F/port.c` |
| `vendor/freertos/src/heap_4.c` | `portable/MemMang/heap_4.c` |

未纳入编译（保持可选、暂不启用）：`croutine.c`（协程，`configUSE_CO_ROUTINES=0`）、
`portable/MemMang/heap_1/2/3/5.c`、其它架构端口、MPU 端口。

## 2. 关键配置（`vendor/freertos/inc/FreeRTOSConfig.h`）

| 配置 | 取值 | 说明 |
| --- | --- | --- |
| `configCPU_CLOCK_HZ` | `SystemCoreClock`（180 MHz） | 跟随 `system_stm32f4xx.c`，改主频不用改这里 |
| `configTICK_RATE_HZ` | 1000 | 1 tick = 1 ms，`osl_delay_ms` 精度即 1 ms |
| `configMAX_PRIORITIES` | 8 | 业务只用 `OSL_PRIO_LOW/NORMAL/HIGH/REALTIME` 四档 |
| `configMINIMAL_STACK_SIZE` | 256 字（1 KB） | 空闲任务栈；`osl_task_create` 要求 ≥ 该值 |
| `configTOTAL_HEAP_SIZE` | 32 KB | heap_4 池，任务栈与内核对象都从这里出 |
| `configCHECK_FOR_STACK_OVERFLOW` | 2 | 溢出走 `vApplicationStackOverflowHook` → panic |
| `configUSE_MALLOC_FAILED_HOOK` | 1 | 堆耗尽走 panic，不静默返回 NULL |
| `configKERNEL_INTERRUPT_PRIORITY` | 15 << 4 | SysTick/PendSV 最低优先级 |
| `configMAX_SYSCALL_INTERRUPT_PRIORITY` | 5 << 4 | 调 `FromISR` 的中断，NVIC 优先级数值必须 ≥ 5 |

**浮点前提（最容易踩的坑）**：CM4F 端口在任务切换时按 FPU 上下文（S16–S31）出栈，
整个工程必须用
`-mfpu=fpv4-sp-d16 -mfloat-abi=hard`
编译。若 toolchain.make 仍是 `-mfloat-abi=soft`，第一次任务切换就会进 UsageFault。
改 `toolchain.make` 时 CPU 三个开关要一起改：

```
CPU := -mcpu=cortex-m4 -mthumb -mfpu=fpv4-sp-d16 -mfloat-abi=hard
```

链接脚本不用改：`heap_4` 的池是 `.bss` 里的 `ucHeap[32768]`，落在 192 KB SRAM1 内。

## 3. 目录与职责

```
osl/
├── core/inc/osl_kernel.h     # 对外唯一 OS 接口
├── core/inc/osl_log.h        # 复用 hal 的日志等级与写口
├── core/src/osl_kernel.c     # 唯一 include FreeRTOS 头的封装源
├── panic/inc/osl_panic.h
├── panic/src/osl_panic.c     # 断言 + HardFault/MemManage/BusFault/UsageFault + 内核钩子
├── vendor/freertos/...       # 内核本体
├── Kconfig / Makefile        # 与 hal 同风格，由 scripts/build/build.py update 生成
└── README.md
```

## 4. 使用方式（apl 侧）

```c
#include "osl_kernel.h"

static void blink_task(void *arg)
{
    (void)arg;
    for (;;) {
        bsl_led_toggle(BSL_LED_GREEN);
        osl_delay_ms(500);          /* 替代裸 SysTick 轮询 */
    }
}

void app_start(void)
{
    if (osl_init() != OSL_OK) { osl_panic("osl init"); }
    if (osl_task_create("blink", blink_task, NULL,
                        OSL_PRIO_NORMAL, 1024, NULL) != OSL_OK) {
        osl_panic("task create");
    }
    osl_start();                    /* 不返回 */
}
```

约定：

1. 任务入口**禁止 return**，返回会被 `osl_task_trampoline` 判为错误并 panic；
2. 业务任务栈 ≥ 1 KB，含浮点运算或 `printf` 的 ≥ 2 KB（FPU 上下文额外 132 B）；
3. 中断里不要调 `osl_delay_ms`；需要唤醒任务时用 `xTaskNotifyFromISR` 等 vendor API，
   且该中断优先级数值必须 ≥ 5（见上表）；
4. 临界区统一 `osl_enter_critical/osl_exit_critical`（BASEPRI 保存/恢复，可嵌套），
   区内不得调用任何阻塞 API。

## 5. 已知取舍

- `osl_task_create` 的上下文结构随任务从堆上分配，任务删除不回收该结构（当前 runtime 不删任务）；
- 暂未封装队列/信号量/事件组（业务可直接用 vendor API，或后续在 `osl/core` 增 `osl_queue.h`）；
- `configSUPPORT_STATIC_ALLOCATION=0`：只用 heap_4，省掉 `vApplicationGetIdleTaskMemory` 两个钩子；
- API 按 `INCLUDE_*` 逐项打开（`vTaskDelay`、`vTaskDelayUntil`、`vTaskDelete`、`vTaskSuspend`、
  `xTaskResumeFromISR`、`uxTaskGetStackHighWaterMark`、`xTaskGetSchedulerState`、`xTaskGetCurrentTaskHandle`），
  没开的函数会被内核裁掉，表现是链接期 undefined，按需补；
- 未启用 `configGENERATE_RUN_TIME_STATS` 与 `configUSE_TRACE_FACILITY`，省 ~1 KB；
- 升级内核时：按第 1 节表格替换文件 → 检查 `FreeRTOSConfig.h` 是否有新增必填项
  （编译器会以 `#error Missing definition` 明确指出）→ 跑一次 `scripts/build/build.py update`。

## 6. 验证记录（2026-12-17，链接级）

框架的 `toolchain.make` / `scripts/build/build.py` / 根 `Kconfig` 尚未就位，`make` 还不能跑，
因此用 `tools/build/win_x86_64/bin/arm-none-eabi-gcc` 直接验证（flags 与 README 第 2 节一致）：

| 项 | 结果 |
| --- | --- |
| 逐文件编译（osl 2 个 + 内核 8 个 + `hal_log.c`） | 0 error / 0 warning |
| 链接（启动文件 + `system_stm32f4xx.c` + 上述目标 + `project/stm32f429_runtime.ld`） | 成功 |
| 尺寸 | text 12 068 B / data 12 B / bss 35 748 B（含 `ucHeap` 32 KB） |
| 向量表 | `g_pfnVectors`、`__rom_start` 均为 `0x08010080`（与 `BSL_VTOR_BASE` 一致） |

验证期修掉的四个真集成缺陷（已落在仓库里）：

1. `FreeRTOSConfig.h` 少 `INCLUDE_vTaskDelay` → `osl_delay_ms` 链接失败；
2. `configSUPPORT_STATIC_ALLOCATION=1` 但没实现 `vApplicationGetIdleTaskMemory` / `...TimerTaskMemory` → 链接失败；
3. 启动文件把所有未接线向量跳到 `UnhandledIRQ_Handler`，osl 没有该符号 → 链接失败（现由 `osl/panic` 提供，打印 IPSR）；
4. `system_stm32f4xx.c` 用 `__rom_start` 写 `SCB->VTOR`，链接脚本没定义 → 链接失败（已在 `project/stm32f429_runtime.ld` 补 `__rom_start = ORIGIN(FLASH)`）。

