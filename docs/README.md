# runtime 分层约定

| 目录 | 职责 | 当前状态 |
| --- | --- | --- |
| `hal/` | 芯片能力：CMSIS 器件头（`chip/register`）、启动文件与 `SystemInit`（`chip/startup`）、ST HAL 60 余个源文件 + `hal_log`（`periph`） | 已实现（ST HAL + 生成式裁剪） |
| `osl/` | 公共底座：FreeRTOS V11.1.0 内核（`vendor/freertos`）、任务/延时/临界区封装（`core`）、panic 与异常入口（`panic`） | 已实现（编译链接通过） |
| `bsl/` | 板级服务：时钟与初始化编排、三色灯驱动、调试串口（同时是 `hal_log` 的写口）、`bsl_log_*`、`bsl_beep`（故障 1 Hz 蜂鸣）、`bsl_wdt`（故障态启动 IWDG、不再喂狗 → 约 6 s 复位） | 已实现 |
| `apl/` | 应用：`main()`、灯语任务、心跳任务、`app_led_fault_*` 故障接口 | 已实现（绿灯 1 Hz / 红灯 1 Hz） |
| `fml/` | 预留：中间件 | 空 |
| `project/` | 链接脚本（`ORIGIN = 0x08020080`）与旧入口的转发 Makefile | 已实现 |
| `configs/` | 变体裁剪表（`userdebug.conf`） | 已实现 |
| `scripts/` | `build.ps1`（make 封装）、`flash.ps1`（OpenOCD 烧录）、`build/build.py`（生成器） | 已实现 |

## 构建怎么走

```
scripts/build/build.py update    # 按目录结构重新生成每层 Kconfig + Makefile
scripts/build/build.py config    # configs/<variant>.conf -> build/<variant>/.config
make                             # 配置 -> 各组件归档 lib<comp>.a -> 链接 runtime.elf/bin
```

- **目录即配置**：每个源文件在 Kconfig 里是一个 `CONFIG_<大写路径>`，默认 `y`；
  Makefile 里按"组件根 → 文件"逐级 `ifeq` 守卫，`configs/userdebug.conf` 点名关掉即可裁剪。
- **组件根归档**：`hal/osl/bsl/apl` 各自把子树目标收进 `build/<variant>/objects/target/lib/lib<组件>.a`；
  `.s` 不进归档，启动文件单独出现在链接命令里，否则 `KEEP(.isr_vector)` 取不到向量表。
- **本机没有 Windows 版 make**：Makefile 的配方依赖 POSIX sh，用 msys 的
  `D:\ExPrograms\DevelopTool\msys64\usr\bin\make.exe`（`scripts/build.ps1` 会自动找）。
- **`%TEMP%` 不可写**：`toolchain.make` 把 `TMP/TEMP` 指到 `build/<variant>/tmp`。
- `make check` 检查三层：分层 include 是否越级、`HAL_LOG_SUB_*` 标签是否与二级目录一致、生成物是否最新。

## 关键约束

- 运行基址 **`0x08020080`**（app 区 `0x08020000` + 128 字节升级包头），必须与
  `project/stm32f429_runtime.ld` 的 `ORIGIN` 和 `bsl/bsl_board.h` 的 `BSL_VTOR_BASE` 三处一致。
- **时钟**：HSI 16 MHz 起 PLL 到 168 MHz（不依赖板载晶振）。`bsl_board.c` 覆盖了 HAL 的弱符号
  `HAL_InitTick()`，**不**启动 SysTick —— SysTick 归 FreeRTOS，否则调度器起来前就会进
  `xPortSysTickHandler`。因此 `HAL_Delay()` 不可用，延时一律 `osl_delay_ms()`。
- **浮点 ABI**：全工程 `-mfpu=fpv4-sp-d16 -mfloat-abi=hard`，与 CM4F 端口一致；混软浮点在首次任务切换进 UsageFault。
- 升级包格式由 boot 仓库定义。**`scripts/flash.ps1` 已经封好整条链**，默认 `-Mode upgrade`
  会先调 `..\boot\tools\mkupdate.py` 打包（128 B 头 + payload），再写 staging 区：

  ```powershell
  .\scripts\flash.ps1                  # 打包 -> 写 staging（0x080E0000）-> 按 RESET 由 boot 安装
  .\scripts\flash.ps1 -Mode install    # 打包 -> 直接写 app 区（0x08020000），跳过 staging
  .\scripts\flash.ps1 -Mode elf        # 只写 runtime.elf：调试器直跑用，boot 不认（没写镜像头）
  .\scripts\flash.ps1 -DryRun          # 只打印 OpenOCD 命令
  ```

- 本镜像既能被 boot 跳转进来，也能被调试器直接下载运行：`bsl_board_init()` 会自己重设 `SCB->VTOR`。
  但**经 boot 启动就必须有镜像头**——裸 elf 只覆盖 `0x08020080` 之后，boot 校验 app 区会失败并 halt。
