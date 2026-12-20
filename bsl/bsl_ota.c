/**
 * @file    bsl_ota.c
 * @brief   OTA 元数据的读取与"启动成功"清零（AT24C02 双副本）。
 *
 * 位操作 I2C 已抽到 bsl_i2c.c：同一份 EEPROM 上还存着 panic 记录（bsl_panic.c），
 * 两处各写一套时序只会让"某一处能读、另一处读不出"这种问题更难查。
 *
 * 元数据布局（与 boot 的 fml_meta.c 必须逐字节一致）：
 *   副本 0 @ 0x00，副本 1 @ 0x80，每份 12 字节：
 *     u32 magic | u16 seq | u8 slot | u8 btry | u16 crc16 | u16 rsvd
 * 写入只覆盖较旧的那一份，任何时刻断电都至少留着一份完整记录。
 */
#include "bsl_board.h"
#include "bsl_i2c.h"
#include "bsl_ota.h"

#include <string.h>

/* --------------------------------------------------------------- 元数据布局 */
#define META_MAGIC      0x544F4F42UL
#define META_COPY0      0x00U
#define META_COPY1      0x80U
#define META_REC_SIZE   12U
#define META_CRC_SPAN   8U

typedef struct {
    uint32_t magic;
    uint16_t seq;
    uint8_t  slot;
    uint8_t  btry;
    uint16_t crc16;
    uint16_t rsvd;
} meta_rec_t;

_Static_assert(sizeof(meta_rec_t) == META_REC_SIZE, "meta_rec_t size mismatch");

static uint16_t crc16(const uint8_t *data, uint32_t len)
{
    uint16_t crc = 0xFFFFU;

    for (uint32_t i = 0U; i < len; i++) {
        crc ^= (uint16_t)((uint16_t)data[i] << 8);
        for (uint32_t b = 0U; b < 8U; b++) {
            crc = ((crc & 0x8000U) != 0U)
                      ? (uint16_t)((uint16_t)(crc << 1) ^ 0x1021U)
                      : (uint16_t)(crc << 1);
        }
    }
    return crc;
}

static int rec_ok(const meta_rec_t *r)
{
    if (r->magic != META_MAGIC || r->slot >= 2U) {
        return 0;
    }
    return (crc16((const uint8_t *)r, META_CRC_SPAN) == r->crc16) ? 1 : 0;
}

static int read_copy(uint8_t base, meta_rec_t *out)
{
    if (bsl_i2c_read(base, (uint8_t *)out, META_REC_SIZE) != 0) {
        return -1;
    }
    return rec_ok(out) ? 0 : -2;
}

int bsl_ota_meta_load(bsl_ota_meta_t *meta)
{
    if (meta == 0) {
        return -1;
    }

    meta_rec_t r0;
    meta_rec_t r1;
    const int ok0 = (read_copy(META_COPY0, &r0) == 0);
    const int ok1 = (read_copy(META_COPY1, &r1) == 0);

    const meta_rec_t *pick;
    if (ok0 != 0 && ok1 != 0) {
        pick = ((int16_t)(r0.seq - r1.seq) > 0) ? &r0 : &r1;
    } else if (ok0 != 0) {
        pick = &r0;
    } else if (ok1 != 0) {
        pick = &r1;
    } else {
        meta->slot  = 0U;
        meta->btry  = 0U;
        meta->seq   = 0U;
        meta->valid = 0;
        return -1;
    }

    meta->slot  = pick->slot;
    meta->btry  = pick->btry;
    meta->seq   = pick->seq;
    meta->valid = 1;
    return 0;
}

int bsl_ota_mark_boot_ok(void)
{
    bsl_ota_meta_t m;

    if (bsl_ota_meta_load(&m) != 0) {
        /* 没有有效元数据（EEPROM 没焊/空白）：boot 走单槽退化路径，无需清 */
        return -1;
    }
    if (m.btry == 0U) {
        return 0;      /* 已经干净，不必每次启动都写 EEPROM */
    }

    meta_rec_t rec;
    memset(&rec, 0, sizeof(rec));
    rec.magic = META_MAGIC;
    rec.seq   = (uint16_t)(m.seq + 1U);
    rec.slot  = m.slot;
    rec.btry  = 0U;
    rec.crc16 = crc16((const uint8_t *)&rec, META_CRC_SPAN);

    /* 写较旧的副本：与 boot 同一策略，掉电总能留一份完整记录。
     * "永远写副本 1"是错的——副本 0 若恰好较新且完整，会被回滚覆盖。 */
    meta_rec_t r0;
    meta_rec_t r1;
    const int ok0 = (read_copy(META_COPY0, &r0) == 0);
    const int ok1 = (read_copy(META_COPY1, &r1) == 0);

    uint8_t target = META_COPY0;
    if (ok0 != 0 && ok1 != 0) {
        target = ((int16_t)(r0.seq - r1.seq) > 0) ? META_COPY1 : META_COPY0;
    } else if (ok0 != 0) {
        target = META_COPY1;
    }

    if (bsl_i2c_write(target, (const uint8_t *)&rec, META_REC_SIZE) != 0) {
        return -2;
    }

    meta_rec_t back;
    if (bsl_i2c_read(target, (uint8_t *)&back, META_REC_SIZE) != 0) {
        return -3;
    }
    return (memcmp(&rec, &back, META_REC_SIZE) == 0) ? 0 : -4;
}
