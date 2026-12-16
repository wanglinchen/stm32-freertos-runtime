# STM32F429IGT6 runtime（app 区应用）
# 链接基址 0x08010080：app 区起始 + 128 字节升级包头
# 需要 arm-none-eabi-gcc 在 PATH 中；Windows 上可直接用 scripts/build.ps1

TARGET   := runtime
BUILD    := build
LDSCRIPT := project/stm32f429_runtime.ld

SRCS := apl/app_main.c \
        bsl/bsl_board.c bsl/bsl_led.c \
        hal/hal_gpio.c hal/hal_time.c hal/hal_uart.c \
        project/startup_stm32f429xx.s

INCLUDES := -Iapl -Ibsl -Ihal -Iproject

CPU      := -mcpu=cortex-m4 -mthumb -mfloat-abi=soft
CFLAGS   := $(CPU) -std=c11 -O2 -g3 -Wall -Wextra -ffunction-sections -fdata-sections $(INCLUDES)
LDFLAGS  := $(CPU) -T$(LDSCRIPT) -nostartfiles -Wl,--gc-sections \
            -Wl,-Map=$(BUILD)/$(TARGET).map -specs=nano.specs -specs=nosys.specs

PREFIX ?= arm-none-eabi-
CC     := $(PREFIX)gcc
OBJCOPY:= $(PREFIX)objcopy
SIZE   := $(PREFIX)size

all: $(BUILD)/$(TARGET).bin

$(BUILD):
	mkdir -p $(BUILD)

$(BUILD)/$(TARGET).elf: $(SRCS) $(LDSCRIPT) | $(BUILD)
	$(CC) $(CFLAGS) $(SRCS) $(LDFLAGS) -o $@
	$(SIZE) $@

$(BUILD)/$(TARGET).bin: $(BUILD)/$(TARGET).elf
	$(OBJCOPY) -O binary $< $@

clean:
	rm -rf $(BUILD)

.PHONY: all clean
