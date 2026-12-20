/**
 * @file    bsl_i2c.c
 */
#include "bsl_i2c.h"
#include "bsl_board.h"

/* --------------------------------------------------------------- 器件参数 */
#define I2C_SCL_PORT    GPIOB
#define I2C_SCL_PIN     GPIO_PIN_6
#define I2C_SDA_PORT    GPIOB
#define I2C_SDA_PIN     GPIO_PIN_7
#define I2C_DEV_ADDR    0x50U      /* AT24C02，7 位地址，A0-A2 接地 */
#define I2C_EEPROM_SIZE 256U
#define I2C_EEPROM_PAGE 8U

/* 168 MHz 下这一圈约 5-6 us，即 ~90 kHz；EEPROM 上限 400 kHz。 */
#define I2C_DLY_LOOPS 200U

/* 168 MHz 下每 1 ms 的空转圈数（约 6 周期/圈，取整后偏长一点，宁慢勿快）。 */
#define I2C_LOOPS_PER_MS 28000U

static void i2c_dly(void)
{
    for (volatile uint32_t i = 0U; i < I2C_DLY_LOOPS; i++) {
        __asm volatile ("nop");
    }
}

void bsl_i2c_busy_ms(uint32_t ms)
{
    for (uint32_t m = 0U; m < ms; m++) {
        for (volatile uint32_t i = 0U; i < I2C_LOOPS_PER_MS; i++) {
            __asm volatile ("nop");
        }
    }
}

void bsl_i2c_init(void)
{
    static int inited = 0;

    if (inited != 0) {
        return;
    }

    __HAL_RCC_GPIOB_CLK_ENABLE();

    GPIO_InitTypeDef gi = {0};
    gi.Pin   = I2C_SCL_PIN | I2C_SDA_PIN;
    gi.Mode  = GPIO_MODE_OUTPUT_OD;   /* 板上已有 4.7K 上拉 */
    gi.Pull  = GPIO_NOPULL;
    gi.Speed = GPIO_SPEED_FREQ_HIGH;
    HAL_GPIO_Init(GPIOB, &gi);

    HAL_GPIO_WritePin(I2C_SCL_PORT, I2C_SCL_PIN, GPIO_PIN_SET);
    HAL_GPIO_WritePin(I2C_SDA_PORT, I2C_SDA_PIN, GPIO_PIN_SET);
    i2c_dly();

    /* 解卡：9 个时钟 + 释放，救回"从机传输中途掉电"造成的总线死锁 */
    for (uint32_t i = 0U; i < 9U; i++) {
        HAL_GPIO_WritePin(I2C_SCL_PORT, I2C_SCL_PIN, GPIO_PIN_RESET);
        i2c_dly();
        HAL_GPIO_WritePin(I2C_SCL_PORT, I2C_SCL_PIN, GPIO_PIN_SET);
        i2c_dly();
    }

    inited = 1;
}

static void scl(uint32_t level)
{
    HAL_GPIO_WritePin(I2C_SCL_PORT, I2C_SCL_PIN, level ? GPIO_PIN_SET : GPIO_PIN_RESET);
}

static void sda(uint32_t level)
{
    HAL_GPIO_WritePin(I2C_SDA_PORT, I2C_SDA_PIN, level ? GPIO_PIN_SET : GPIO_PIN_RESET);
}

static uint32_t sda_read(void)
{
    /* 开漏输出模式下 IDR 仍反映真实电平，不用切输入方向 */
    return (HAL_GPIO_ReadPin(I2C_SDA_PORT, I2C_SDA_PIN) == GPIO_PIN_SET) ? 1UL : 0UL;
}

static void i2c_start(void)
{
    sda(1U);
    scl(1U);
    i2c_dly();
    sda(0U);
    i2c_dly();
    scl(0U);
    i2c_dly();
}

static void i2c_stop(void)
{
    sda(0U);
    i2c_dly();
    scl(1U);
    i2c_dly();
    sda(1U);
    i2c_dly();
}

static int i2c_write_byte(uint8_t byte)
{
    for (uint32_t i = 0U; i < 8U; i++) {
        sda(((uint32_t)byte >> (7U - i)) & 1UL);
        i2c_dly();
        scl(1U);
        i2c_dly();
        scl(0U);
    }

    sda(1U);
    i2c_dly();
    scl(1U);
    i2c_dly();
    const uint32_t ack = sda_read();
    scl(0U);
    i2c_dly();

    return (ack == 0UL) ? 0 : -1;
}

static uint8_t i2c_read_byte(int send_ack)
{
    uint8_t byte = 0U;

    sda(1U);
    for (uint32_t i = 0U; i < 8U; i++) {
        i2c_dly();
        scl(1U);
        i2c_dly();
        byte = (uint8_t)((byte << 1) | (uint8_t)sda_read());
        scl(0U);
    }

    sda(send_ack ? 0U : 1U);
    i2c_dly();
    scl(1U);
    i2c_dly();
    scl(0U);
    sda(1U);
    i2c_dly();

    return byte;
}

int bsl_i2c_probe(void)
{
    bsl_i2c_init();

    i2c_start();
    const int ack = i2c_write_byte((uint8_t)(I2C_DEV_ADDR << 1));
    i2c_stop();
    return (ack == 0) ? 0 : -1;
}

int bsl_i2c_read(uint8_t addr, uint8_t *buf, uint16_t len)
{
    if ((buf == 0) || (len == 0U) || ((uint32_t)addr + len > I2C_EEPROM_SIZE)) {
        return -1;
    }
    bsl_i2c_init();

    i2c_start();
    if (i2c_write_byte((uint8_t)(I2C_DEV_ADDR << 1)) != 0) {
        i2c_stop();
        return -2;
    }
    if (i2c_write_byte(addr) != 0) {
        i2c_stop();
        return -2;
    }

    i2c_start();
    if (i2c_write_byte((uint8_t)((I2C_DEV_ADDR << 1) | 1U)) != 0) {
        i2c_stop();
        return -2;
    }
    for (uint16_t i = 0U; i < len; i++) {
        buf[i] = i2c_read_byte(((i + 1U) < len) ? 1 : 0);
    }
    i2c_stop();
    return 0;
}

int bsl_i2c_write(uint8_t addr, const uint8_t *buf, uint16_t len)
{
    if ((buf == 0) || (len == 0U) || ((uint32_t)addr + len > I2C_EEPROM_SIZE)) {
        return -1;
    }
    bsl_i2c_init();

    uint8_t  mem  = addr;
    uint16_t left = len;
    const uint8_t *p = buf;

    while (left > 0U) {
        /* AT24C02 一页 8 字节，跨页必须拆开，否则地址在页内回卷 */
        const uint16_t page_left = (uint16_t)(I2C_EEPROM_PAGE - (mem % I2C_EEPROM_PAGE));
        const uint16_t chunk = (left < page_left) ? left : page_left;

        i2c_start();
        if ((i2c_write_byte((uint8_t)(I2C_DEV_ADDR << 1)) != 0) ||
            (i2c_write_byte(mem) != 0)) {
            i2c_stop();
            return -2;
        }
        for (uint16_t i = 0U; i < chunk; i++) {
            if (i2c_write_byte(p[i]) != 0) {
                i2c_stop();
                return -2;
            }
        }
        i2c_stop();
        bsl_i2c_busy_ms(6U);   /* 内部写周期最大 5 ms，取 6 ms 留余量 */

        mem  = (uint8_t)(mem + chunk);
        p   += chunk;
        left = (uint16_t)(left - chunk);
    }
    return 0;
}
