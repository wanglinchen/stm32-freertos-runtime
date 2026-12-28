# runtime 分层约定

| 目录 | 职责 | 当前状态 |
| --- | --- | --- |
| `hal/` | 芯片能力：CMSIS 器件头（`chip/register`）、启动文件与 `SystemInit`（`chip/startup`）、ST HAL 60 余个源文件 + `hal_log`（`periph`） | 已实现（ST HAL + 生成式裁剪） |
| `osl/` | 公共底座：FreeRTOS V11.1.0 内核（`vendor/freertos`）、任务/延时/临界区封装（`core`）、panic 与异常入口（`panic`） | 已实现（编译链接通过） |
| `bsl/` | 板级服务：时钟与初始化编排、三色灯驱动、调试串口（同时是 `hal_log` 的写口）、`bsl_log_*`、`bsl_beep`（故障 1 Hz 蜂鸣）、`bsl_wdt`（故障态启动 IWDG、不再喂狗 → 约 6 s 复位） | 已实现 |
| `apl/` | 应用：`main()`、灯语任务、心跳任务、`app_led_fault_*` 故障接口 | 已实现（绿灯 1 Hz / 红灯 1 Hz） |
| `fml/` | 预留：中间件 | 空 |
| `project/` | 工程配置与板级描述：`dts/`（三份 dtsi → `out/dts/fire.dtb` → `fire_dtb.s` 的 `.incbin`）、`config/`（`defconfig_common` + 各档位 defconfig） | 已实现（DTB 内嵌，见下） |
| `hal/chip/linker` | 唯一的链接脚本 `stm32f429igx_flash.ld`（FLASH 基址/长度由 `--defsym __slot_origin/__slot_len` 传） | 已实现 |
| `scripts/` | `build.ps1`（make 封装）、`flash.ps1`（OpenOCD 烧录）、`build/build.py`（生成器） | 已实现 |

## 构建怎么走

```
scripts/build/build.py update    # 按目录结构重新生成每层 Kconfig + Makefile
scripts/build/build.py config    # project/config/*.defconfig -> build/<variant>/.config
scripts/build/build.py dts       # project/dts/*.dtsi -> out/dts/fire.dts -> dtc -> fire.dtb
make                             # 配置 -> 各组件归档 lib<comp>.a -> DTB -> 链接 runtime.elf/bin
```

- **目录即配置**：每个源文件在 Kconfig 里是一个 `CONFIG_<大写路径>`，默认 `y`；
  Makefile 里按"组件根 → 文件"逐级 `ifeq` 守卫。裁剪写在
  `project/config/stm32f429_defconfig_<variant>` 的 `USER_CUSTOM` 区（`# CONFIG_X is not set`）。
  配置分两层：`stm32f429_defconfig_common`（各档共用，HAL 底座）→ `stm32f429_defconfig_<variant>`
  （档位差异，同名覆盖），不再给每个档位各抄一份公共项。
- **启动文件与链接脚本只有一份，都在 `hal/chip`**：`startup/src/startup_stm32f429xx.s`、
  `linker/stm32f429igx_flash.ld`。`project/` 里不放副本，避免"改了一份没改另一份"。
- **DTB 内嵌**：`project/dts` 三份 dtsi（芯片默认 GPIO / 板级 IO 占用 / 手写板级设备）合成
  `out/dts/fire.dts`，dtc 编成 `out/dts/fire.dtb`（诊断零容忍，Warning 即失败），再由
  `fire_dtb.s` 的 `.incbin` 进 `.dtb` 段（`bsl_dtb_start/_end`，ld 里 KEEP 住）。
  `EMBED_DTB=0 make` 可以暂时不链 DTB —— 当前 runtime **还没有 FDT 消费方**，DTB 只占 ROM
  （约 81 KB，slot A 从 24.5% 涨到 27.6%）。
- **组件根归档**：`hal/osl/bsl/apl` 各自把子树目标收进 `build/<variant>/objects/target/lib/lib<组件>.a`；
  `.s` 不进归档，启动文件与 `fire_dtb.o` 单独出现在链接命令里，否则 `KEEP(.isr_vector)` /
  `KEEP(.dtb)` 取不到。
- **本机没有 Windows 版 make**：Makefile 的配方依赖 POSIX sh，用 msys 的
  `D:\ExPrograms\DevelopTool\msys64\usr\bin\make.exe`（`scripts/build.ps1` 会自动找）。
- **`%TEMP%` 不可写**：`toolchain.make` 把 `TMP/TEMP` 指到 `build/<variant>/tmp`。
- `make check` 检查三层：分层 include 是否越级、`HAL_LOG_SUB_*` 标签是否与二级目录一致、生成物是否最新。

## 关键约束

- 运行基址 **`0x08020080`**（app 区 `0x08020000` + 128 字节升级包头），由 `make SLOT=a` 传给
  `hal/chip/linker/stm32f429igx_flash.ld` 的 `__slot_origin`；改槽常量要同时改这里与 boot 的分区表，
  否则 boot 会跳进空洞。
- **RAM 只到 `0x20020000`**（128 KB）：F429 的 192 KB SRAM 不是连续一段（SRAM1 112K + SRAM2 16K
  在 `0x20000000~0x2001FFFF`，64 KB CCM 在 `0x10000000`）。写 192K 会让 `_estack` 落在无存储器地址。
- **时钟**：HSI 16 MHz 起 PLL 到 168 MHz（不依赖板载晶振）。`bsl_board.c` 覆盖了 HAL 的弱符号
  `HAL_InitTick()`，**不**启动 SysTick —— SysTick 归 FreeRTOS，否则调度器起来前就会进
  `xPortSysTickHandler`。因此 `HAL_Delay()` 不可用，延时一律 `osl_delay_ms()`。
- **浮点 ABI**：全工程 `-mfpu=fpv4-sp-d16 -mfloat-abi=hard`，与 CM4F 端口一致；混软浮点在首次任务切换进 UsageFault。
- 升级包格式由 boot 仓库定义。**`scripts/flash.ps1` 已经封好整条链**，默认 `-Mode upgrade`
  会先调 `..\boot\scripts\boot.py pack` 打包（128 B 头 + payload），再写 staging 区：

  ```powershell
  .\scripts\flash.ps1                  # 打包 -> 写 staging（0x080E0000）-> 按 RESET 由 boot 安装
  .\scripts\flash.ps1 -Mode install    # 打包 -> 直接写 app 区（0x08020000），跳过 staging
  .\scripts\flash.ps1 -Mode elf        # 只写 runtime.elf：调试器直跑用，boot 不认（没写镜像头）
  .\scripts\flash.ps1 -DryRun          # 只打印 OpenOCD 命令
  ```

- 本镜像既能被 boot 跳转进来，也能被调试器直接下载运行：`bsl_board_init()` 会自己重设 `SCB->VTOR`。
  但**经 boot 启动就必须有镜像头**——裸 elf 只覆盖 `0x08020080` 之后，boot 校验 app 区会失败并 halt。
