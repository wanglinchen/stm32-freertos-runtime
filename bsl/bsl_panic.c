/**
 * @file    bsl_panic.c
 */
#include "bsl_panic.h"
#include "bsl_board.h"
#include "bsl_i2c.h"

#include <stddef.h>
#include <string.h>

_Static_assert(sizeof(bsl_panic_rec_t) == BSL_PANIC_REC_SIZE, "panic record size mismatch");
/* 与 boot 的 fml_panic.h 逐字节对齐：偏移错一位，boot 打印出来的就是垃圾 */
_Static_assert(offsetof(bsl_panic_rec_t, kind)  == 4U,  "kind offset");
_Static_assert(offsetof(bsl_panic_rec_t, count) == 6U,  "count offset");
_Static_assert(offsetof(bsl_panic_rec_t, pc)    == 8U,  "pc offset");
_Static_assert(offsetof(bsl_panic_rec_t, cfsr)  == 16U, "cfsr offset");
_Static_assert(offsetof(bsl_panic_rec_t, crc16) == 28U, "crc16 offset");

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

static int rec_ok(const bsl_panic_rec_t *r)
{
    if (r->magic != BSL_PANIC_MAGIC) {
        return 0;
    }
    return (crc16((const uint8_t *)r, BSL_PANIC_CRC_SPAN) == r->crc16) ? 1 : 0;
}

int bsl_panic_rec_load(bsl_panic_rec_t *out)
{
    if (out == 0) {
        return -1;
    }
    if (bsl_i2c_read(BSL_PANIC_ADDR, (uint8_t *)out, BSL_PANIC_REC_SIZE) != 0) {
        return -1;
    }
    return (rec_ok(out) != 0) ? 0 : -1;
}

int bsl_panic_rec_clear(void)
{
    uint8_t zero[BSL_PANIC_REC_SIZE];

    memset(zero, 0, sizeof(zero));
    return (bsl_i2c_write(BSL_PANIC_ADDR, zero, BSL_PANIC_REC_SIZE) == 0) ? 0 : -1;
}

int bsl_panic_rec_save(uint8_t kind, uint32_t pc, uint32_t lr,
                       uint32_t cfsr, uint32_t hfsr)
{
    bsl_panic_rec_t rec;
    bsl_panic_rec_t old;

    memset(&rec, 0, sizeof(rec));

    /* 连续崩溃次数：读得到旧记录就在原计数上 +1，读不到就从 1 开始。
     * 这个数比"boot 侧 btry"更直接：btry 是启动尝试，count 是崩溃次数。 */
    rec.count = 1U;
    if (bsl_panic_rec_load(&old) == 0 && old.count < 0xFFFFU) {
        rec.count = (uint16_t)(old.count + 1U);
    }

    rec.kind = kind;
    rec.slot = (uint8_t)((SCB->VTOR - 0x08000000UL) >= 0x00080000UL)
                   ? 1U : 0U;          /* B 槽起始 0x08080000，A 槽 0x08020000 */
    rec.pc   = pc;
    rec.lr   = lr;
    rec.cfsr = cfsr;
    rec.hfsr = hfsr;
    rec.magic = BSL_PANIC_MAGIC;

    /* 两步提交：先写 body（magic 字段写 0），再补 magic + crc16。
     * 中途掉电只会留下 magic=0 的半条记录，boot 侧判为"无记录"。 */
    rec.magic = 0U;
    rec.crc16 = crc16((const uint8_t *)&rec, BSL_PANIC_CRC_SPAN);
    if (bsl_i2c_write(BSL_PANIC_ADDR, (const uint8_t *)&rec, BSL_PANIC_REC_SIZE) != 0) {
        return -1;
    }

    rec.magic = BSL_PANIC_MAGIC;
    rec.crc16 = crc16((const uint8_t *)&rec, BSL_PANIC_CRC_SPAN);
    /* 只重写包含 magic 与 crc16 的两段：
     * magic 在 0xE0（页 28 的第 0 字节），crc16 在 0xFC（页 31 的第 4 字节）。 */
    if (bsl_i2c_write(BSL_PANIC_ADDR, (const uint8_t *)&rec.magic, 4U) != 0) {
        return -2;
    }
    if (bsl_i2c_write((uint8_t)(BSL_PANIC_ADDR + 28U),
                      (const uint8_t *)&rec.crc16, 2U) != 0) {
        return -3;
    }
    return 0;
}
