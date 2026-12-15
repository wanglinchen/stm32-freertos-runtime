#include "hal_gpio.h"

void hal_gpio_config(gpio_regs_t *port, uint32_t pin,
                     uint32_t mode, uint32_t otype, uint32_t speed, uint32_t pull)
{
    const uint32_t pos = pin * 2U;

    port->MODER = (port->MODER & ~(0x3UL << pos)) | ((mode & 0x3UL) << pos);

    /* OTYPER / OSPEEDR 每引脚只有 1 bit，用读改写避免动到邻居 */
    port->OTYPER = (port->OTYPER & ~(1UL << pin)) | ((otype & 0x1UL) << pin);
    port->OSPEEDR = (port->OSPEEDR & ~(0x3UL << pos)) | ((speed & 0x3UL) << pos);
    port->PUPDR = (port->PUPDR & ~(0x3UL << pos)) | ((pull & 0x3UL) << pos);
}

void hal_gpio_write(gpio_regs_t *port, uint32_t pin, int level)
{
    if (level) {
        port->BSRR = (1UL << pin);            /* 置位 */
    } else {
        port->BSRR = (1UL << (pin + 16U));    /* 复位 */
    }
}

void hal_gpio_toggle(gpio_regs_t *port, uint32_t pin)
{
    const uint32_t mask = (1UL << pin);
    port->ODR ^= mask;
}

int hal_gpio_read(gpio_regs_t *port, uint32_t pin)
{
    return (port->IDR & (1UL << pin)) ? 1 : 0;
}
