/**
 * @file    bsl_panic.h
 * @brief   把崩溃现场写进 EEPROM（0xE0 起 32 字节），供下次 boot 打印。
 *
 * 用法约束：
 *   只允许在"中断已关、调度器已停"的 panic 路径里调用。内部用忙等 I2C，
 *   不依赖 tick/HAL_Delay，因此不会在崩溃现场二次挂死。
 *
 * 与 boot 的 fml_panic.h 布局必须逐字节一致，改动要两边同时改：
 *   0xE0 magic u32 | kind u8 | slot u8 | count u16 | pc u32 | lr u32
 *   0xF0 cfsr u32 | hfsr u32 | rsvd u32 | crc16 u16 | rsvd2 u16
 */
#ifndef BSL_PANIC_H
#define BSL_PANIC_H

#include <stdint.h>

#define BSL_PANIC_MAGIC     0x494E4150UL   /* 'P''A''N''I' */
#define BSL_PANIC_ADDR      0xE0U
#define BSL_PANIC_REC_SIZE  32U
#define BSL_PANIC_CRC_SPAN  28U
#define BSL_PANIC_SLOT_NONE 0xFFU

/* kind：与 boot fml_panic.h 同值 */
#define BSL_PANIC_KIND_HARDFAULT   0U
#define BSL_PANIC_KIND_MEMMANAGE   1U
#define BSL_PANIC_KIND_BUSFAULT    2U
#define BSL_PANIC_KIND_USAGEFAULT  3U
#define BSL_PANIC_KIND_ASSERT      4U
#define BSL_PANIC_KIND_PANIC       5U
#define BSL_PANIC_KIND_IRQ         6U
#define BSL_PANIC_KIND_STACK       7U
#define BSL_PANIC_KIND_HEAP        8U

typedef struct {
    uint32_t magic;
    uint8_t  kind;
    uint8_t  slot;
    uint16_t count;
    uint32_t pc;
    uint32_t lr;
    uint32_t cfsr;
    uint32_t hfsr;
    uint32_t rsvd;
    uint16_t crc16;
    uint16_t rsvd2;
} bsl_panic_rec_t;

/**
 * @brief 记录一次崩溃：count 在旧记录基础上 +1（连续崩溃次数）。
 * @return 0 成功；负值 = EEPROM 不在或写失败（调用方不应因此改变崩溃处理流程）
 * @note  先写前 30 字节、最后写 magic：掉电只会留下"magic 不匹配"的半条记录。
 */
int bsl_panic_rec_save(uint8_t kind, uint32_t pc, uint32_t lr,
                       uint32_t cfsr, uint32_t hfsr);

/** 读记录：0 = 有效记录（填 out），-1 = 无记录/损坏/器件不在。 */
int bsl_panic_rec_load(bsl_panic_rec_t *out);

/** 清记录（boot 打印后由 boot 侧清；runtime 侧一般只在恢复默认时用）。 */
int bsl_panic_rec_clear(void);

#endif /* BSL_PANIC_H */
