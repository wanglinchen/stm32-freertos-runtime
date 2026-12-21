# runtime 顶层构建入口：配置 -> 各组件 -> 链接。
#
# 目录级的 Kconfig/Makefile 全部由 scripts/build/build.py 生成，本文件手写且稳定。
# 常用：
#   make                      # userdebug，配置 + 编译 + 链接
#   make BUILD_VARIANT=release
#   make check                # 分层依赖 / 日志标签 / 生成物一致性
#   make clean
#
# 注意：本机 make 只能用 msys 那份（D:\ExPrograms\DevelopTool\msys64\usr\bin\make.exe），
# Makefile 里的 `if [ -f ... ]`、单引号 python 调用都走 POSIX sh。

PROJECT_ROOT := $(abspath $(dir $(lastword $(MAKEFILE_LIST))))
BUILD_VARIANT ?= userdebug
.DEFAULT_GOAL := all

# PROJECT_ROOT 归一化、BUILD_DIR/TARGET_DIR、PATH/TMP 统一由 toolchain.make 给出
include $(PROJECT_ROOT)/toolchain.make
-include $(PROJECT_ROOT)/build/$(BUILD_VARIANT)/.config

# 组件顺序 = 归档顺序 = 链接顺序。空组件（fml）等有源文件再加进来。
COMPONENTS := hal osl bsl apl
LIBS := $(addprefix $(TARGET_DIR)/lib/lib,$(addsuffix .a,$(COMPONENTS)))

# 启动文件不进归档，必须单独出现在链接命令里，否则 ENTRY/KEEP(.isr_vector) 取不到向量表。
# 启动文件与链接脚本都属 hal/chip（芯片相关的东西只有这一份）：启动在
# hal/chip/startup/src，链接脚本是 hal/chip/linker/stm32f429igx_flash.ld（见 toolchain.make）。
STARTUP_OBJ := $(BUILD_DIR)/hal/chip/startup/src/startup_stm32f429xx.o

# 整板 DTB：project/dts 三份 dtsi → out/dts/fire.dtb → project/dts/fire_dtb.s 的 .incbin。
# project 不是 COMPONENTS 里的一层，所以这两个产物也像启动文件一样单独进最终链接命令；
# DTB 落 out/（构建产物，不入库），.incbin 的路径相对 assembler 的 CWD（= 工程根）。
DTB      := $(PROJECT_ROOT)/out/dts/fire.dtb
DTB_SRC  := $(PROJECT_ROOT)/project/dts/fire_dtb.s
DTB_OBJ  := $(BUILD_DIR)/project/dts/fire_dtb.o
DTS_SRCS := $(wildcard $(PROJECT_ROOT)/project/dts/*.dtsi)

# 当前 runtime 还没有 FDT 消费方，DTB 只占 ROM（约 81 KB）。需要瘦身时：
#   make EMBED_DTB=0
# 等 bsl_fdt 接进来、真读 DTB 了，就该把这个开关去掉（默认永远内嵌）。
EMBED_DTB ?= 1
ifeq ($(EMBED_DTB),0)
DTB_OBJ :=
endif

# ---- A/B 双槽（REQ-OTA-001 R-AB-1）----------------------------------------
# 同一份源码链接到两个槽：目标文件共用，只有链接地址不同。
#   make SLOT=a   -> 0x08020080（384 KB 槽，扇区 5-7）
#   make SLOT=b   -> 0x08080080（512 KB 槽，扇区 8-11）
# 产物 runtime.bin / runtime-b.bin，pack.ps1 直接拿去加 128 B 头。
SLOT ?= a
ifeq ($(SLOT),b)
SLOT_ORIGIN := 0x08080080
SLOT_LEN    := 0x7FF80
else
SLOT_ORIGIN := 0x08020080
SLOT_LEN    := 0x5FF80
endif
LDFLAGS += -Wl,--defsym=__slot_origin=$(SLOT_ORIGIN) -Wl,--defsym=__slot_len=$(SLOT_LEN)

BIN := $(TARGET_DIR)/bin/runtime$(if $(filter b,$(SLOT)),-b,)
ELF := $(BIN).elf

# 换了 SLOT 必须重链：make 只看文件时间，不跟踪命令行变化，用槽标记强制失效。
SLOT_STAMP := $(TARGET_DIR)/bin/.slot-$(SLOT)

.PHONY: all components config dts check clean

all:
	@$(PYTHON) $(PROJECT_ROOT)/scripts/build/build.py config $(BUILD_VARIANT)
	@$(MAKE) --no-print-directory components
	@$(MAKE) --no-print-directory $(ELF)

components:
	@for c in $(COMPONENTS); do \
		echo "==> $$c"; \
		$(MAKE) --no-print-directory -C $(PROJECT_ROOT)/$$c all || exit 1; \
	done

config:
	@$(PYTHON) $(PROJECT_ROOT)/scripts/build/build.py config $(BUILD_VARIANT)

dts:
	@$(PYTHON) $(PROJECT_ROOT)/scripts/build/build.py dts

# dtc 编 DTB：任一 dtsi 或生成器改了都要重编（否则改引脚不生效，
# 现象和"驱动没编进去"完全一样，最难查）。
$(DTB): $(DTS_SRCS) $(PROJECT_ROOT)/scripts/build/build.py
	@$(PYTHON) $(PROJECT_ROOT)/scripts/build/build.py dts

# DTB 作为 .incbin 的输入，必须显式依赖：只依赖 .s 的话，改 DTS 后不会重编 .o，
# 最终镜像里还是上一版的板级事实。
$(DTB_OBJ): $(DTB_SRC) $(DTB) $(PROJECT_ROOT)/toolchain.make
	@mkdir -p $(dir $@)
	@echo "AS $@"
	$(CC) $(ASFLAGS) -c $< -o $@

# 依赖必须写上归档与启动 .o：否则 lib 重编了、elf 还在，make 认为"已最新"，
# 结果烧进去的是上一版驱动（改引脚不生效，最容易被误判成"硬件坏了"）。
$(SLOT_STAMP):
	@mkdir -p $(dir $@)
	@rm -f $(TARGET_DIR)/bin/.slot-*
	@touch $@

# 依赖里必须带上链接脚本与 toolchain.make：换 ld（RAM/ROM 布局、段排布）或换 LDFLAGS
# 时源文件没变，make 会认为 elf 已最新，烧进去的还是上一版布局。
$(ELF): $(LIBS) $(STARTUP_OBJ) $(DTB_OBJ) $(SLOT_STAMP) $(LD_SCRIPT) $(PROJECT_ROOT)/toolchain.make
	@mkdir -p $(dir $@) $(TMP_DIR)
	@echo "LD $@ (slot $(SLOT) @ $(SLOT_ORIGIN))"
	$(CC) $(LDFLAGS) -o $@ $(STARTUP_OBJ) $(DTB_OBJ) -Wl,--start-group $(LIBS) -Wl,--end-group
	$(OBJCOPY) -O binary $@ $(BIN).bin
	@echo "--- 产物"
	$(SIZE) $@
	$(NM) -n $@ | grep -E ' (__rom_start|g_pfnVectors|main|app_main|osl_start)$$' || true

check:
	@$(PYTHON) $(PROJECT_ROOT)/scripts/build/build.py check

clean:
	@$(PYTHON_RM) "$(BUILD_DIR)"
