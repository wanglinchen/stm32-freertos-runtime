# 自动生成，勿手改。刷新：python3 scripts/build/build.py update
PROJECT_ROOT := $(abspath $(dir $(lastword $(MAKEFILE_LIST)))/..)
BUILD_VARIANT ?= userdebug
.DEFAULT_GOAL := all
# PROJECT_ROOT 归一化、BUILD_DIR/TARGET_DIR、PATH/TMP 统一由 toolchain.make 给出
include $(PROJECT_ROOT)/toolchain.make
-include $(PROJECT_ROOT)/build/$(BUILD_VARIANT)/.config

INCLUDE_DIRS :=
INCLUDE_DIRS += $(PROJECT_ROOT)/osl/core/inc
INCLUDE_DIRS += $(PROJECT_ROOT)/osl/panic/inc
INCLUDE_DIRS += $(PROJECT_ROOT)/osl/vendor/freertos/inc
INCLUDE_DIRS += $(PROJECT_ROOT)/osl/vendor/freertos/inc/portable/GCC/ARM_CM4F
INCLUDE_DIRS += $(PROJECT_ROOT)/hal/arch/inc
INCLUDE_DIRS += $(PROJECT_ROOT)/hal/chip/register/inc
INCLUDE_DIRS += $(PROJECT_ROOT)/hal/periph/inc
INCLUDE_DIRS += $(PROJECT_ROOT)/bsl
INCLUDE_DIRS += $(PROJECT_ROOT)/apl/main
INCLUDES := $(addprefix -I,$(INCLUDE_DIRS))

FLAG_DEPS := $(wildcard $(PROJECT_ROOT)/toolchain.make) $(wildcard $(PROJECT_ROOT)/build/$(BUILD_VARIANT)/.config)

LOCAL_OBJS :=

ARCHIVE_OBJS :=
ifeq ($(CONFIG_APL),y)
ifeq ($(CONFIG_APL_MAIN),y)
ifeq ($(CONFIG_APL_MAIN_APP_FAULT),y)
ARCHIVE_OBJS += $(BUILD_DIR)/apl/main/app_fault.o
endif
endif
endif
ifeq ($(CONFIG_APL),y)
ifeq ($(CONFIG_APL_MAIN),y)
ifeq ($(CONFIG_APL_MAIN_APP_MAIN),y)
ARCHIVE_OBJS += $(BUILD_DIR)/apl/main/app_main.o
endif
endif
endif
ifeq ($(CONFIG_APL),y)
ifeq ($(CONFIG_APL_MAIN),y)
ifeq ($(CONFIG_APL_MAIN_APP_PANIC),y)
ARCHIVE_OBJS += $(BUILD_DIR)/apl/main/app_panic.o
endif
endif
endif

.PHONY: all clean subdirs

LIB := $(TARGET_DIR)/lib/libapl.a

all: subdirs
	@$(MAKE) --no-print-directory $(LIB)

subdirs:
	@$(MAKE) --no-print-directory -C $(PROJECT_ROOT)/apl/main all

$(LIB): $(ARCHIVE_OBJS)
	@mkdir -p $(dir $@) $(TMP_DIR)
	@echo "AR $@"
	@if [ -f "$@" ]; then $(AR) d "$@" $$($(AR) t "$@") >/dev/null 2>&1 || true; fi
	$(AR) rcs $@ $(ARCHIVE_OBJS)

clean:
	@$(PYTHON_RM) "$(BUILD_DIR)/apl" "$(TARGET_DIR)/lib/libapl.a"
