/**
 * @file    bsl_i2c.h
 * @brief   AT24C02（I2C1：SCL=PB6 / SDA=PB7）位操作读写，供 OTA 元数据与 panic 记录共用。
 *
 * 为什么不用硬件 I2C：
 *   本工程只有 ~300 B 的 EEPROM 数据，硬件 I2C 的错误恢复（BUSY 卡死、总线仲裁）
 *   代码量比位操作还大；开漏 + 板上 4.7K 上拉，位操作天然能"9 个时钟解卡"。
 *
 * 为什么延时是忙等而不是 HAL_Delay/osl_delay：
 *   这份代码要在 panic 阶段可用（写崩溃现场），那时调度器已停、中断已关，
 *   任何依赖 tick 的延时都会永久挂死。
 */
#ifndef BSL_I2C_H
#define BSL_I2C_H

#include <stdint.h>

/** 初始化 SCL/SDA 为开漏输出并释放总线（发 9 个时钟解卡）。幂等。 */
void bsl_i2c_init(void);

/** 探测器件是否应答：0 = 在，负值 = 不在。 */
int bsl_i2c_probe(void);

/**
 * @brief 从 addr 起读 len 字节。
 * @return 0 成功；-1 参数非法；-2 器件无应答/越界
 */
int bsl_i2c_read(uint8_t addr, uint8_t *buf, uint16_t len);

/**
 * @brief 从 addr 起写 len 字节（按 8 B 页拆分，每页后等写周期）。
 * @return 0 成功；-1 参数非法；-2 器件无应答/越界
 */
int bsl_i2c_write(uint8_t addr, const uint8_t *buf, uint16_t len);

/** 忙等 ms 毫秒（panic 安全，不依赖 tick）。 */
void bsl_i2c_busy_ms(uint32_t ms);

#endif /* BSL_I2C_H */
