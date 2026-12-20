/* STM32F429IGT6 runtime 链接脚本（A/B 双槽通用）
 *
 * 槽起始与长度由构建时传入（runtime/Makefile 的 SLOT 变量转成 --defsym）：
 *   SLOT=a  __slot_origin=0x08020080  __slot_len=0x5FF80   （384 KB 槽，扇区 5-7）
 *   SLOT=b  __slot_origin=0x08080080  __slot_len=0x7FF80   （512 KB 槽，扇区 8-11）
 * 两边都已含 128 字节升级包头的偏移。
 * 未传 defsym 时退回 A 槽，保证直接调 gcc 也能链出来。
 *
 * 注意：ORIGIN 必须 128 字节对齐（SCB->VTOR 要求 bits[6:0] 为 0）；
 *       代码不再写死 VTOR，而是取 __rom_start，换槽构建无需改源码。
 */
ENTRY(Reset_Handler)

MEMORY
{
  FLASH (rx)  : ORIGIN = DEFINED(__slot_origin) ? __slot_origin : 0x08020080,
                LENGTH = DEFINED(__slot_len) ? __slot_len : 0x5FF80
  RAM   (rwx) : ORIGIN = 0x20000000, LENGTH = 128K
}

_estack = ORIGIN(RAM) + LENGTH(RAM);
/* system_stm32f4xx.c 用它写 SCB->VTOR；ORIGIN 已含 128 B 头偏移且 128 对齐 */
__rom_start = ORIGIN(FLASH);
_Min_Heap_Size  = 0x200;
_Min_Stack_Size = 0x800;

SECTIONS
{
  .isr_vector :
  {
    . = ALIGN(4);
    KEEP(*(.isr_vector))
    . = ALIGN(4);
  } >FLASH

  .text :
  {
    . = ALIGN(4);
    *(.text)
    *(.text*)
    *(.glue_7)
    *(.glue_7t)
    *(.eh_frame)
    KEEP(*(.init))
    KEEP(*(.fini))
    . = ALIGN(4);
    _etext = .;
  } >FLASH

  .rodata :
  {
    . = ALIGN(4);
    *(.rodata)
    *(.rodata*)
    . = ALIGN(4);
  } >FLASH

  _sidata = LOADADDR(.data);

  .data :
  {
    . = ALIGN(4);
    _sdata = .;
    *(.data)
    *(.data*)
    . = ALIGN(4);
    _edata = .;
  } >RAM AT> FLASH

  .bss :
  {
    . = ALIGN(4);
    _sbss = .;
    __bss_start__ = _sbss;
    *(.bss)
    *(.bss*)
    *(COMMON)
    . = ALIGN(4);
    _ebss = .;
    __bss_end__ = _ebss;
  } >RAM

  ._user_heap_stack :
  {
    . = ALIGN(8);
    PROVIDE(end = .);
    PROVIDE(_end = .);
    . = . + _Min_Heap_Size;
    . = . + _Min_Stack_Size;
    . = ALIGN(8);
  } >RAM

  .ARM.attributes 0 : { *(.ARM.attributes) }
}
