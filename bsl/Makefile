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
-include $(BUILD_DIR)/bsl/bsl_beep.d
-include $(BUILD_DIR)/bsl/bsl_board.d
-include $(BUILD_DIR)/bsl/bsl_i2c.d
-include $(BUILD_DIR)/bsl/bsl_led.d
-include $(BUILD_DIR)/bsl/bsl_ota.d
-include $(BUILD_DIR)/bsl/bsl_panic.d
-include $(BUILD_DIR)/bsl/bsl_uart.d
-include $(BUILD_DIR)/bsl/bsl_wdt.d

ifeq ($(CONFIG_BSL),y)
ifeq ($(CONFIG_BSL_BSL_BEEP),y)
LOCAL_OBJS += $(BUILD_DIR)/bsl/bsl_beep.o
$(BUILD_DIR)/bsl/bsl_beep.o: $(PROJECT_ROOT)/bsl/bsl_beep.c $(FLAG_DEPS)
	@mkdir -p $(dir $@) $(TMP_DIR)
	@echo "CC $<"
	$(CC) $(CFLAGS) -MMD -MP -MF $(BUILD_DIR)/bsl/bsl_beep.d -c $< -o $@
	@"$(PYTHON)" -c 'import os,sys,time; t=time.time(); [os.utime(p,(t,t)) for p in sys.argv[1:]]' $@ $(BUILD_DIR)/bsl/bsl_beep.d
endif
endif

ifeq ($(CONFIG_BSL),y)
ifeq ($(CONFIG_BSL_BSL_BOARD),y)
LOCAL_OBJS += $(BUILD_DIR)/bsl/bsl_board.o
$(BUILD_DIR)/bsl/bsl_board.o: $(PROJECT_ROOT)/bsl/bsl_board.c $(FLAG_DEPS)
	@mkdir -p $(dir $@) $(TMP_DIR)
	@echo "CC $<"
	$(CC) $(CFLAGS) -MMD -MP -MF $(BUILD_DIR)/bsl/bsl_board.d -c $< -o $@
	@"$(PYTHON)" -c 'import os,sys,time; t=time.time(); [os.utime(p,(t,t)) for p in sys.argv[1:]]' $@ $(BUILD_DIR)/bsl/bsl_board.d
endif
endif

ifeq ($(CONFIG_BSL),y)
ifeq ($(CONFIG_BSL_BSL_I2C),y)
LOCAL_OBJS += $(BUILD_DIR)/bsl/bsl_i2c.o
$(BUILD_DIR)/bsl/bsl_i2c.o: $(PROJECT_ROOT)/bsl/bsl_i2c.c $(FLAG_DEPS)
	@mkdir -p $(dir $@) $(TMP_DIR)
	@echo "CC $<"
	$(CC) $(CFLAGS) -MMD -MP -MF $(BUILD_DIR)/bsl/bsl_i2c.d -c $< -o $@
	@"$(PYTHON)" -c 'import os,sys,time; t=time.time(); [os.utime(p,(t,t)) for p in sys.argv[1:]]' $@ $(BUILD_DIR)/bsl/bsl_i2c.d
endif
endif

ifeq ($(CONFIG_BSL),y)
ifeq ($(CONFIG_BSL_BSL_LED),y)
LOCAL_OBJS += $(BUILD_DIR)/bsl/bsl_led.o
$(BUILD_DIR)/bsl/bsl_led.o: $(PROJECT_ROOT)/bsl/bsl_led.c $(FLAG_DEPS)
	@mkdir -p $(dir $@) $(TMP_DIR)
	@echo "CC $<"
	$(CC) $(CFLAGS) -MMD -MP -MF $(BUILD_DIR)/bsl/bsl_led.d -c $< -o $@
	@"$(PYTHON)" -c 'import os,sys,time; t=time.time(); [os.utime(p,(t,t)) for p in sys.argv[1:]]' $@ $(BUILD_DIR)/bsl/bsl_led.d
endif
endif

ifeq ($(CONFIG_BSL),y)
ifeq ($(CONFIG_BSL_BSL_OTA),y)
LOCAL_OBJS += $(BUILD_DIR)/bsl/bsl_ota.o
$(BUILD_DIR)/bsl/bsl_ota.o: $(PROJECT_ROOT)/bsl/bsl_ota.c $(FLAG_DEPS)
	@mkdir -p $(dir $@) $(TMP_DIR)
	@echo "CC $<"
	$(CC) $(CFLAGS) -MMD -MP -MF $(BUILD_DIR)/bsl/bsl_ota.d -c $< -o $@
	@"$(PYTHON)" -c 'import os,sys,time; t=time.time(); [os.utime(p,(t,t)) for p in sys.argv[1:]]' $@ $(BUILD_DIR)/bsl/bsl_ota.d
endif
endif

ifeq ($(CONFIG_BSL),y)
ifeq ($(CONFIG_BSL_BSL_PANIC),y)
LOCAL_OBJS += $(BUILD_DIR)/bsl/bsl_panic.o
$(BUILD_DIR)/bsl/bsl_panic.o: $(PROJECT_ROOT)/bsl/bsl_panic.c $(FLAG_DEPS)
	@mkdir -p $(dir $@) $(TMP_DIR)
	@echo "CC $<"
	$(CC) $(CFLAGS) -MMD -MP -MF $(BUILD_DIR)/bsl/bsl_panic.d -c $< -o $@
	@"$(PYTHON)" -c 'import os,sys,time; t=time.time(); [os.utime(p,(t,t)) for p in sys.argv[1:]]' $@ $(BUILD_DIR)/bsl/bsl_panic.d
endif
endif

ifeq ($(CONFIG_BSL),y)
ifeq ($(CONFIG_BSL_BSL_UART),y)
LOCAL_OBJS += $(BUILD_DIR)/bsl/bsl_uart.o
$(BUILD_DIR)/bsl/bsl_uart.o: $(PROJECT_ROOT)/bsl/bsl_uart.c $(FLAG_DEPS)
	@mkdir -p $(dir $@) $(TMP_DIR)
	@echo "CC $<"
	$(CC) $(CFLAGS) -MMD -MP -MF $(BUILD_DIR)/bsl/bsl_uart.d -c $< -o $@
	@"$(PYTHON)" -c 'import os,sys,time; t=time.time(); [os.utime(p,(t,t)) for p in sys.argv[1:]]' $@ $(BUILD_DIR)/bsl/bsl_uart.d
endif
endif

ifeq ($(CONFIG_BSL),y)
ifeq ($(CONFIG_BSL_BSL_WDT),y)
LOCAL_OBJS += $(BUILD_DIR)/bsl/bsl_wdt.o
$(BUILD_DIR)/bsl/bsl_wdt.o: $(PROJECT_ROOT)/bsl/bsl_wdt.c $(FLAG_DEPS)
	@mkdir -p $(dir $@) $(TMP_DIR)
	@echo "CC $<"
	$(CC) $(CFLAGS) -MMD -MP -MF $(BUILD_DIR)/bsl/bsl_wdt.d -c $< -o $@
	@"$(PYTHON)" -c 'import os,sys,time; t=time.time(); [os.utime(p,(t,t)) for p in sys.argv[1:]]' $@ $(BUILD_DIR)/bsl/bsl_wdt.d
endif
endif

ARCHIVE_OBJS :=
ifeq ($(CONFIG_BSL),y)
ifeq ($(CONFIG_BSL_BSL_BEEP),y)
ARCHIVE_OBJS += $(BUILD_DIR)/bsl/bsl_beep.o
endif
endif
ifeq ($(CONFIG_BSL),y)
ifeq ($(CONFIG_BSL_BSL_BOARD),y)
ARCHIVE_OBJS += $(BUILD_DIR)/bsl/bsl_board.o
endif
endif
ifeq ($(CONFIG_BSL),y)
ifeq ($(CONFIG_BSL_BSL_I2C),y)
ARCHIVE_OBJS += $(BUILD_DIR)/bsl/bsl_i2c.o
endif
endif
ifeq ($(CONFIG_BSL),y)
ifeq ($(CONFIG_BSL_BSL_LED),y)
ARCHIVE_OBJS += $(BUILD_DIR)/bsl/bsl_led.o
endif
endif
ifeq ($(CONFIG_BSL),y)
ifeq ($(CONFIG_BSL_BSL_OTA),y)
ARCHIVE_OBJS += $(BUILD_DIR)/bsl/bsl_ota.o
endif
endif
ifeq ($(CONFIG_BSL),y)
ifeq ($(CONFIG_BSL_BSL_PANIC),y)
ARCHIVE_OBJS += $(BUILD_DIR)/bsl/bsl_panic.o
endif
endif
ifeq ($(CONFIG_BSL),y)
ifeq ($(CONFIG_BSL_BSL_UART),y)
ARCHIVE_OBJS += $(BUILD_DIR)/bsl/bsl_uart.o
endif
endif
ifeq ($(CONFIG_BSL),y)
ifeq ($(CONFIG_BSL_BSL_WDT),y)
ARCHIVE_OBJS += $(BUILD_DIR)/bsl/bsl_wdt.o
endif
endif

.PHONY: all clean subdirs

LIB := $(TARGET_DIR)/lib/libbsl.a

all: subdirs
	@$(MAKE) --no-print-directory $(LIB)

subdirs:

$(LIB): $(ARCHIVE_OBJS)
	@mkdir -p $(dir $@) $(TMP_DIR)
	@echo "AR $@"
	@if [ -f "$@" ]; then $(AR) d "$@" $$($(AR) t "$@") >/dev/null 2>&1 || true; fi
	$(AR) rcs $@ $(ARCHIVE_OBJS)

clean:
	@$(PYTHON_RM) "$(BUILD_DIR)/bsl" "$(TARGET_DIR)/lib/libbsl.a"
