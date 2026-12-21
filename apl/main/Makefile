# 自动生成，勿手改。刷新：python3 scripts/build/build.py update
PROJECT_ROOT := $(abspath $(dir $(lastword $(MAKEFILE_LIST)))/../..)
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
-include $(BUILD_DIR)/apl/main/app_fault.d
-include $(BUILD_DIR)/apl/main/app_main.d
-include $(BUILD_DIR)/apl/main/app_panic.d

ifeq ($(CONFIG_APL),y)
ifeq ($(CONFIG_APL_MAIN),y)
ifeq ($(CONFIG_APL_MAIN_APP_FAULT),y)
LOCAL_OBJS += $(BUILD_DIR)/apl/main/app_fault.o
$(BUILD_DIR)/apl/main/app_fault.o: $(PROJECT_ROOT)/apl/main/app_fault.c $(FLAG_DEPS)
	@mkdir -p $(dir $@) $(TMP_DIR)
	@echo "CC $<"
	$(CC) $(CFLAGS) -MMD -MP -MF $(BUILD_DIR)/apl/main/app_fault.d -c $< -o $@
	@"$(PYTHON)" -c 'import os,sys,time; t=time.time(); [os.utime(p,(t,t)) for p in sys.argv[1:]]' $@ $(BUILD_DIR)/apl/main/app_fault.d
endif
endif
endif

ifeq ($(CONFIG_APL),y)
ifeq ($(CONFIG_APL_MAIN),y)
ifeq ($(CONFIG_APL_MAIN_APP_MAIN),y)
LOCAL_OBJS += $(BUILD_DIR)/apl/main/app_main.o
$(BUILD_DIR)/apl/main/app_main.o: $(PROJECT_ROOT)/apl/main/app_main.c $(FLAG_DEPS)
	@mkdir -p $(dir $@) $(TMP_DIR)
	@echo "CC $<"
	$(CC) $(CFLAGS) -MMD -MP -MF $(BUILD_DIR)/apl/main/app_main.d -c $< -o $@
	@"$(PYTHON)" -c 'import os,sys,time; t=time.time(); [os.utime(p,(t,t)) for p in sys.argv[1:]]' $@ $(BUILD_DIR)/apl/main/app_main.d
endif
endif
endif

ifeq ($(CONFIG_APL),y)
ifeq ($(CONFIG_APL_MAIN),y)
ifeq ($(CONFIG_APL_MAIN_APP_PANIC),y)
LOCAL_OBJS += $(BUILD_DIR)/apl/main/app_panic.o
$(BUILD_DIR)/apl/main/app_panic.o: $(PROJECT_ROOT)/apl/main/app_panic.c $(FLAG_DEPS)
	@mkdir -p $(dir $@) $(TMP_DIR)
	@echo "CC $<"
	$(CC) $(CFLAGS) -MMD -MP -MF $(BUILD_DIR)/apl/main/app_panic.d -c $< -o $@
	@"$(PYTHON)" -c 'import os,sys,time; t=time.time(); [os.utime(p,(t,t)) for p in sys.argv[1:]]' $@ $(BUILD_DIR)/apl/main/app_panic.d
endif
endif
endif

.PHONY: all clean

all: $(LOCAL_OBJS)

clean:
	@$(PYTHON_RM) "$(BUILD_DIR)/apl/main"
