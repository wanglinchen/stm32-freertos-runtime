/**
 * @file    bsl_ota.h
 * @brief   runtime 侧对 OTA 元数据的唯一职责：**报告本次启动成功**。
 *
 * boot 跳转前会把 EEPROM 里的 `btry` +1，只有 runtime 跑到这里才算这次尝试成功，
 * 由本模块把它清 0。如果不清，boot 连续 3 次启动后就会判定这个槽"起不来"而回滚——
 * 所以这个调用不是可选项，是 A/B 回滚判据的另一半（REQ-OTA-001 R-AB-6）。
 *
 * 元数据布局与 boot/fml/fml_meta.h 保持一致：
 *   副本 0 @ 0x00、副本 1 @ 0x80，每条 12 B：
 *     u32 magic | u16 seq | u8 slot | u8 btry | u16 crc16 | u16 rsvd
 */
#ifndef BSL_OTA_H
#define BSL_OTA_H

#include <stdint.h>

typedef struct {
    uint8_t  slot;      /* 当前生效槽：0 = A，1 = B */
    uint8_t  btry;      /* boot 记下的尝试次数 */
    uint16_t seq;
    int      valid;     /* 1 = EEPROM 里有有效记录 */
} bsl_ota_meta_t;

/** 读元数据；0 = 有效，-1 = EEPROM 不可用或无有效记录。 */
int bsl_ota_meta_load(bsl_ota_meta_t *meta);

/** 清零 btry（本次启动成功）。返回 0 表示已落盘；<0 失败但调用方不应因此停机。 */
int bsl_ota_mark_boot_ok(void);

#endif /* BSL_OTA_H */
