# runtime/project/dts

板级事实（哪几个脚组成 LED / 按键 / 蜂鸣器 / 串口）的唯一真源在这里。
三份 `*.dtsi` 合成一张树、编成 DTB、内嵌进固件；C 侧不再有第二份板级常量。

## 三份文件谁定义什么

| 文件 | 性质 | 内容 |
| --- | --- | --- |
| `stm32f429_gpio_default.dtsi` | 生成物，勿手改 | 芯片复位态：每个 GPIO 控制器 + 每个脚的 `pinctrl_*` 节点（`pinmux = <port pin mode af>`） |
| `fire_gpio_overlay.dtsi` | 生成物，勿手改 | 野火 F429 挑战者 V2 的板级 IO 占用：走复用的脚写实际 AF，纯 GPIO 脚留默认输入态，网络名与连接说明写 `brd,*` 属性留档 |
| `fire_board.dtsi` | **手写**，随板变更 | 根节点下的设备节点片段：`leds` / `keys` / `beep` / `debug_serial` / `i2c` / `clocks`，写的是 `compatible`、`gpios`、极性、PWM 通道 |
| `fire_dtb.s` | 手写 | 用 `.incbin "out/dts/fire.dtb"` 把 DTB 塞进只读段 `.dtb`，导出 `bsl_dtb_start` / `bsl_dtb_end` |

合成规则由 `scripts/build/build.py` 的 `cmd_dts()` 实现（`build_dts_text()` 是纯函数）：

```text
/dts-v1/;  / { model/compatible/#address-cells/#size-cells;
               <fire_board.dtsi 原文>
               soc     { <stm32f429_gpio_default.dtsi 的 soc 内部> };
               pinctrl { <fire_gpio_overlay.dtsi 的 soc 内部> }; };
```

overlay 的引脚组落在 `/pinctrl` 下而不是 `/soc` 下：它描述的是"板子怎么用这
些脚"，不是芯片的地址映射，混进 `soc` 会撞 dtc 的 `simple_bus_reg` 检查
（`soc` 下的节点必须有 `reg`），一撞就是上百条 Warning。

## 怎么跑

```powershell
python scripts/build/build.py dts     # 或在 runtime 下 make dts
# dts: out/dts/fire.dts -> out/dts/fire.dtb（83433 B）
make                                  # 顺带把 fire_dtb.o 链进 runtime.elf
make EMBED_DTB=0                      # 暂时不内嵌 DTB（当前还没有 FDT 消费方时用它瘦身）
```

- `out/dts/` 是构建产物（`runtime/.gitignore` 已忽略 `out/`），`*.dtsi` 入库，改动能 review。
- **dtc 诊断零容忍**：Warning 也判失败。dtsi 少一个 `reg`、引一个未定义的 label，
  编出来的 DTB 照样"能用"，但板级事实已经错了，必须在构建期拦住。
- dtc 取 `tools/build/win_x86_64/bin/dtc.exe`（与工具链一起入库），没有才退回 PATH。
- `fire_dtb.o` 显式依赖 `out/dts/fire.dtb`：只依赖 `.s` 的话，改了 dtsi 不会重编 `.o`，
  镜像里还是上一版板级事实，现象和"驱动没编进去"一模一样。
- `.incbin` 的路径相对 assembler 的 CWD（= 工程根），所以只能写 `out/dts/fire.dtb`；
  `as -I` 对 `.incbin` 无效。目录层级一动必须同步这一行。

## 现状与已知限制

- **DDTB 已内嵌，但 runtime 还没有 FDT 消费方**（没有 `bsl_fdt`）：这 83 KB 目前只占 ROM
  （slot A 从 24.5% 涨到 27.6%，仍在 384 KB 内）。`make EMBED_DTB=0` 可关掉。
- 三份 dtsi 是从参考工程（`stm32-freertos-bak/project/dts`）原样搬来的，**内容未按本仓重新核对**：
  其中 `leds`/`beep`/`keys`/`debug_serial` 的引脚与极性需要与 `bsl/bsl_board.h` 逐项对一遍，
  等 `bsl_fdt` 接入时一起做。在此之前不要把 DTB 当板级事实的生效来源。
- 生成这两份自动 dtsi 的 `gen_dts.py` 在 `docs/hardware/pinmap/`，数据源是两份 xlsx；
  要改引脚就改 xlsx 再跑生成器，**不要手改** `*_gpio_default.dtsi` / `fire_gpio_overlay.dtsi`。
