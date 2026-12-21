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
ifeq ($(CONFIG_OSL),y)
ifeq ($(CONFIG_OSL_CORE),y)
ifeq ($(CONFIG_OSL_CORE_SRC),y)
ifeq ($(CONFIG_OSL_CORE_SRC_OSL_KERNEL),y)
ARCHIVE_OBJS += $(BUILD_DIR)/osl/core/src/osl_kernel.o
endif
endif
endif
endif
ifeq ($(CONFIG_OSL),y)
ifeq ($(CONFIG_OSL_PANIC),y)
ifeq ($(CONFIG_OSL_PANIC_SRC),y)
ifeq ($(CONFIG_OSL_PANIC_SRC_OSL_PANIC),y)
ARCHIVE_OBJS += $(BUILD_DIR)/osl/panic/src/osl_panic.o
endif
endif
endif
endif
ifeq ($(CONFIG_OSL),y)
ifeq ($(CONFIG_OSL_VENDOR),y)
ifeq ($(CONFIG_OSL_VENDOR_FREERTOS),y)
ifeq ($(CONFIG_OSL_VENDOR_FREERTOS_SRC),y)
ifeq ($(CONFIG_OSL_VENDOR_FREERTOS_SRC_EVENT_GROUPS),y)
ARCHIVE_OBJS += $(BUILD_DIR)/osl/vendor/freertos/src/event_groups.o
endif
endif
endif
endif
endif
ifeq ($(CONFIG_OSL),y)
ifeq ($(CONFIG_OSL_VENDOR),y)
ifeq ($(CONFIG_OSL_VENDOR_FREERTOS),y)
ifeq ($(CONFIG_OSL_VENDOR_FREERTOS_SRC),y)
ifeq ($(CONFIG_OSL_VENDOR_FREERTOS_SRC_HEAP_4),y)
ARCHIVE_OBJS += $(BUILD_DIR)/osl/vendor/freertos/src/heap_4.o
endif
endif
endif
endif
endif
ifeq ($(CONFIG_OSL),y)
ifeq ($(CONFIG_OSL_VENDOR),y)
ifeq ($(CONFIG_OSL_VENDOR_FREERTOS),y)
ifeq ($(CONFIG_OSL_VENDOR_FREERTOS_SRC),y)
ifeq ($(CONFIG_OSL_VENDOR_FREERTOS_SRC_LIST),y)
ARCHIVE_OBJS += $(BUILD_DIR)/osl/vendor/freertos/src/list.o
endif
endif
endif
endif
endif
ifeq ($(CONFIG_OSL),y)
ifeq ($(CONFIG_OSL_VENDOR),y)
ifeq ($(CONFIG_OSL_VENDOR_FREERTOS),y)
ifeq ($(CONFIG_OSL_VENDOR_FREERTOS_SRC),y)
ifeq ($(CONFIG_OSL_VENDOR_FREERTOS_SRC_PORT),y)
ARCHIVE_OBJS += $(BUILD_DIR)/osl/vendor/freertos/src/port.o
endif
endif
endif
endif
endif
ifeq ($(CONFIG_OSL),y)
ifeq ($(CONFIG_OSL_VENDOR),y)
ifeq ($(CONFIG_OSL_VENDOR_FREERTOS),y)
ifeq ($(CONFIG_OSL_VENDOR_FREERTOS_SRC),y)
ifeq ($(CONFIG_OSL_VENDOR_FREERTOS_SRC_QUEUE),y)
ARCHIVE_OBJS += $(BUILD_DIR)/osl/vendor/freertos/src/queue.o
endif
endif
endif
endif
endif
ifeq ($(CONFIG_OSL),y)
ifeq ($(CONFIG_OSL_VENDOR),y)
ifeq ($(CONFIG_OSL_VENDOR_FREERTOS),y)
ifeq ($(CONFIG_OSL_VENDOR_FREERTOS_SRC),y)
ifeq ($(CONFIG_OSL_VENDOR_FREERTOS_SRC_STREAM_BUFFER),y)
ARCHIVE_OBJS += $(BUILD_DIR)/osl/vendor/freertos/src/stream_buffer.o
endif
endif
endif
endif
endif
ifeq ($(CONFIG_OSL),y)
ifeq ($(CONFIG_OSL_VENDOR),y)
ifeq ($(CONFIG_OSL_VENDOR_FREERTOS),y)
ifeq ($(CONFIG_OSL_VENDOR_FREERTOS_SRC),y)
ifeq ($(CONFIG_OSL_VENDOR_FREERTOS_SRC_TASKS),y)
ARCHIVE_OBJS += $(BUILD_DIR)/osl/vendor/freertos/src/tasks.o
endif
endif
endif
endif
endif
ifeq ($(CONFIG_OSL),y)
ifeq ($(CONFIG_OSL_VENDOR),y)
ifeq ($(CONFIG_OSL_VENDOR_FREERTOS),y)
ifeq ($(CONFIG_OSL_VENDOR_FREERTOS_SRC),y)
ifeq ($(CONFIG_OSL_VENDOR_FREERTOS_SRC_TIMERS),y)
ARCHIVE_OBJS += $(BUILD_DIR)/osl/vendor/freertos/src/timers.o
endif
endif
endif
endif
endif

.PHONY: all clean subdirs

LIB := $(TARGET_DIR)/lib/libosl.a

all: subdirs
	@$(MAKE) --no-print-directory $(LIB)

subdirs:
	@$(MAKE) --no-print-directory -C $(PROJECT_ROOT)/osl/core all
	@$(MAKE) --no-print-directory -C $(PROJECT_ROOT)/osl/panic all
	@$(MAKE) --no-print-directory -C $(PROJECT_ROOT)/osl/vendor all

$(LIB): $(ARCHIVE_OBJS)
	@mkdir -p $(dir $@) $(TMP_DIR)
	@echo "AR $@"
	@if [ -f "$@" ]; then $(AR) d "$@" $$($(AR) t "$@") >/dev/null 2>&1 || true; fi
	$(AR) rcs $@ $(ARCHIVE_OBJS)

clean:
	@$(PYTHON_RM) "$(BUILD_DIR)/osl" "$(TARGET_DIR)/lib/libosl.a"
