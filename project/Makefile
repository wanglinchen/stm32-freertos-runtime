# 兼容入口：真正的构建在 runtime/Makefile（配置 + 各组件归档 + 链接）。
#
# 为什么还留着这个文件：老习惯是 `make -C project`。现在源码按 hal/osl/bsl/apl
# 分层、由 Kconfig 裁剪，单靠一份手写 SRCS 清单必然与实际目录脱节，所以这里只转发。
# 用法：make            → 等价于在 runtime/ 下 make
#       make clean      → 清掉 out/<variant>/objects
#       make flash      → 构建 + 打包 + 烧 staging（scripts/flash.ps1，需 OpenOCD + 探针）

.PHONY: all clean check flash

all:
	@$(MAKE) --no-print-directory -C .. all

clean:
	@$(MAKE) --no-print-directory -C .. clean

check:
	@$(MAKE) --no-print-directory -C .. check

flash:
	@$(MAKE) --no-print-directory -C .. all
	@powershell -NoProfile -ExecutionPolicy Bypass -File ../scripts/flash.ps1
