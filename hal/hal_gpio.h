/**
 * @file    hal_gpio.h
 * @brief   最薄的一层 GPIO 抽象：配置单个引脚、读写电平。
 */
#ifndef HAL_GPIO_H
#define HAL_GPIO_H

#include <stdint.h>
#include "stm32f4_regs.h"

void hal_gpio_config(gpio_regs_t *port, uint32_t pin,
                     uint32_t mode, uint32_t otype, uint32_t speed, uint32_t pull);
void hal_gpio_write(gpio_regs_t *port, uint32_t pin, int level);
void hal_gpio_toggle(gpio_regs_t *port, uint32_t pin);
int  hal_gpio_read(gpio_regs_t *port, uint32_t pin);

#endif /* HAL_GPIO_H */
