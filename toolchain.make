# 工具链定义（全工程唯一一份）。所有生成的 Makefile 都 include 本文件。
#
# 换工具链只改这里：把 TC_DIR 指到 arm-none-eabi-* 所在目录即可（bin/ 下要有 gcc/ar/objcopy）。
# 路径统一用正斜杠：既要被 msys 的 make/sh 吃，也要能被 Windows 原生 exe 接受。

# msys 的 make 靠 /usr/bin 里的 sh/mkdir/cygpath/rm 跑配方和 $(shell)，
# Windows 的 PATH 里没有这些；不补这一行会报 "mkdir: No such file or directory"。
# 必须放在所有 $(shell ...) 之前，否则 $(shell cygpath ...) 找不到 cygpath。
export PATH := /usr/bin:/bin:$(PATH)

# msys 的 abspath 给出 /d/Users/...，而 arm-none-eabi-gcc.exe 生成 .d 时会把参数
# 归一成 D:/Users/...。两边写法不一致时 `-include *.d` 里的依赖规则挂不到真实目标上，
# 结果是"改头文件不触发重编"。这里统一成 Windows 原生形式。
PROJECT_ROOT := $(shell cygpath -m "$(PROJECT_ROOT)" 2>/dev/null || echo "$(PROJECT_ROOT)")

# 构建目录也在这里统一算：必须在 PROJECT_ROOT 归一化**之后**展开，
# 各目录的 Makefile 只给 PROJECT_ROOT 和 BUILD_VARIANT，不再自己定义 BUILD_DIR。
# 产物统一落在 runtime/build/<variant>/ 下（与 boot 仓的 boot/build/ 对齐，不再用 out/）。
BUILD_VARIANT ?= userdebug
BUILD_ROOT := $(PROJECT_ROOT)/build
BUILD_DIR  := $(BUILD_ROOT)/$(BUILD_VARIANT)/objects
TARGET_DIR := $(BUILD_DIR)/target

TC_DIR     := $(PROJECT_ROOT)/../tools/build/win_x86_64/bin
TC_SYSROOT := $(PROJECT_ROOT)/../tools/build/win_x86_64/arm-none-eabi

CC      := $(TC_DIR)/arm-none-eabi-gcc.exe
AS      := $(TC_DIR)/arm-none-eabi-gcc.exe
AR      := $(TC_DIR)/arm-none-eabi-ar.exe
OBJCOPY := $(TC_DIR)/arm-none-eabi-objcopy.exe
OBJDUMP := $(TC_DIR)/arm-none-eabi-objdump.exe
SIZE    := $(TC_DIR)/arm-none-eabi-size.exe
NM      := $(TC_DIR)/arm-none-eabi-nm.exe

# 生成器与清理用 python（不依赖系统 PATH 之外的第三方包）
PYTHON    ?= python
PYTHON_RM := $(PYTHON) -c "import shutil,sys; [shutil.rmtree(p, True) if __import__('os').path.isdir(p) else (__import__('os').remove(p) if __import__('os').path.exists(p) else None) for p in sys.argv[1:]]"

# msys 的 make 靠 /usr/bin 里的 sh/mkdir/rm 跑配方，Windows 的 PATH 里没有这些；
# 不补这一行会报 "mkdir: No such file or directory"。
export PATH := /usr/bin:/bin:$(PATH)

# gcc/ar 的临时文件默认落在 %TEMP%，这台机器上 %TEMP% 不可写（建文件被拒）。
# 统一改到构建目录下，随 build/ 一起被清掉。
TMP_DIR := $(BUILD_ROOT)/$(BUILD_VARIANT)/tmp
export TMP  := $(TMP_DIR)
export TEMP := $(TMP_DIR)

# ---------------------------------------------------------------- CPU 与浮点
# CM4F 端口按 FPU 上下文出栈，全工程必须硬浮点；与 soft 混链会在首次任务切换进 UsageFault。
CPU := -mcpu=cortex-m4 -mthumb -mfpu=fpv4-sp-d16 -mfloat-abi=hard

# 芯片宏由器件头自己补 USE_HAL_DRIVER，这里不要重复定义（否则触发 redefined 警告）。
DEFINES := -DSTM32F429xx

# 必须用递归展开（= 而不是 :=）：$(INCLUDES) 由各目录的 Makefile 在 include 本文件
# 之后才定义，立即展开会拿到空值，编译时就没有任何 -I，报 stm32f4xx.h 找不到。
CFLAGS   = $(CPU) $(DEFINES) -std=c11 -O2 -g3 -Wall -Wextra -ffunction-sections -fdata-sections $(INCLUDES)
ASFLAGS  = $(CPU) -g3

# newlib-nano 的 specs 必须给绝对路径：gcc 的默认搜索路径里找不到，会报 "cannot read spec file 'nano'"。
SPEC_NANO  := $(TC_SYSROOT)/lib/nano.specs
SPEC_NOSYS := $(TC_SYSROOT)/lib/nosys.specs

# 链接脚本在 hal/chip/linker：芯片相关的两件东西（启动文件、链接脚本）只有这一份，
# project/ 里不再放副本。脚本里 FLASH 的 ORIGIN/LENGTH 由 --defsym __slot_origin/__slot_len 传，
# 具体值由根 Makefile 按 SLOT=a|b 给出（见 Makefile 的 A/B 双槽段）。
LD_SCRIPT := $(PROJECT_ROOT)/hal/chip/linker/stm32f429igx_flash.ld

# -nostartfiles：启动文件由 hal/chip/startup 提供；--gc-sections 掉未用代码（ST HAL 整天被拉进来）。
LDFLAGS := $(CPU) -nostartfiles -Wl,--gc-sections -Wl,--print-memory-usage \
           --specs=$(SPEC_NANO) --specs=$(SPEC_NOSYS) -T $(LD_SCRIPT)
