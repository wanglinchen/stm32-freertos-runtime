# runtime 分层约定

| 目录 | 职责 | 当前状态 |
| --- | --- | --- |
| `hal/` | 最薄硬件抽象：寄存器定义、GPIO、USART、SysTick 时基 | 已实现 |
| `bsl/` | 板级/服务层：时钟与初始化编排、LED 驱动（引脚与极性集中在此） | 已实现 |
| `apl/` | 应用逻辑：`app_main.c` 主循环 | 已实现（最小可验证版本） |
| `project/` | 启动文件、链接脚本（`ORIGIN = 0x08010080`）、Makefile | 已实现 |
| `fml/`、`fml/lib/` | 预留：中间件与第三方库 | 空（`.gitkeep`） |
| `osl/` | 预留：OS 抽象层，接 FreeRTOS 等 | 空（`.gitkeep`） |
| `tools/`、`scripts/` | 打包辅助与构建/烧录脚本 | 构建脚本已实现 |

## 关键约束

- 本镜像的运行基址是 **`0x08010080`**（app 区 `0x08010000` + 128 字节升级包头），必须与 `project/stm32f429_runtime.ld` 的 `ORIGIN` 和 `bsl/bsl_board.h` 的 `BSL_VTOR_BASE` 三处一致。
- 升级包格式由 boot 仓库定义：用 `..\boot\scripts\pack.ps1 -Bin .\build\runtime.bin` 打包，用 `..\boot\scripts\flash.ps1 -Mode update` 烧到 staging 区。
- 本应用既能被 boot 跳转进来，也能被调试器直接下载运行：`bsl_board_init()` 里会自己设置 `SCB->VTOR`。
