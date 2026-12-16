/**
 * @file    stm32f4_regs.h
 * @brief   STM32F4 最小寄存器定义（只覆盖 runtime 用到的外设）。
 *
 * 不依赖 CMSIS / HAL；与 boot 仓库中的同名文件保持独立副本，
 * 两个仓库可各自演进（HAL 层属于各自的可交付单元）。
 */
#ifndef STM32F4_REGS_H
#define STM32F4_REGS_H

#include <stdint.h>

#define REG32(addr) (*(volatile uint32_t *)(addr))

/* ------------------------------------------------------------------ RCC */
#define RCC_BASE        0x40023800UL
#define RCC_CR          REG32(RCC_BASE + 0x00U)
#define RCC_PLLCFGR     REG32(RCC_BASE + 0x04U)
#define RCC_CFGR        REG32(RCC_BASE + 0x08U)
#define RCC_AHB1ENR     REG32(RCC_BASE + 0x30U)
#define RCC_APB2ENR     REG32(RCC_BASE + 0x44U)

#define RCC_CR_HSION        (1UL << 0)
#define RCC_CR_HSIRDY       (1UL << 1)
#define RCC_CFGR_SW_HSI     0x0UL
#define RCC_CFGR_SWS_MASK   (0x3UL << 2)
#define RCC_CFGR_SWS_HSI    (0x0UL << 2)
#define RCC_CFGR_PPRE1_DIV1 (0x0UL << 10)
#define RCC_CFGR_PPRE2_DIV1 (0x0UL << 13)

#define RCC_AHB1ENR_GPIOAEN (1UL << 0)
#define RCC_AHB1ENR_GPIOBEN (1UL << 1)
#define RCC_AHB1ENR_GPIOCEN (1UL << 2)
#define RCC_AHB1ENR_GPIODEN (1UL << 3)
#define RCC_AHB1ENR_GPIOEEN (1UL << 4)
#define RCC_AHB1ENR_GPIOFEN (1UL << 5)
#define RCC_AHB1ENR_GPIOGEN (1UL << 6)
#define RCC_AHB1ENR_GPIOHEN (1UL << 7)

#define RCC_APB2ENR_USART1EN (1UL << 4)

/* ----------------------------------------------------------------- GPIO */
typedef struct {
    volatile uint32_t MODER;
    volatile uint32_t OTYPER;
    volatile uint32_t OSPEEDR;
    volatile uint32_t PUPDR;
    volatile uint32_t IDR;
    volatile uint32_t ODR;
    volatile uint32_t BSRR;
    volatile uint32_t LCKR;
    volatile uint32_t AFR[2];
} gpio_regs_t;

#define GPIOA ((gpio_regs_t *)0x40020000UL)
#define GPIOB ((gpio_regs_t *)0x40020400UL)
#define GPIOC ((gpio_regs_t *)0x40020800UL)
#define GPIOD ((gpio_regs_t *)0x40020C00UL)
#define GPIOE ((gpio_regs_t *)0x40021000UL)
#define GPIOF ((gpio_regs_t *)0x40021400UL)
#define GPIOG ((gpio_regs_t *)0x40021800UL)
#define GPIOH ((gpio_regs_t *)0x40021C00UL)

#define GPIO_MODE_INPUT     0x0U
#define GPIO_MODE_OUTPUT    0x1U
#define GPIO_MODE_AF        0x2U
#define GPIO_MODE_ANALOG    0x3U

#define GPIO_OTYPE_PP       0x0U
#define GPIO_OTYPE_OD       0x1U

#define GPIO_SPEED_LOW      0x0U
#define GPIO_SPEED_MEDIUM   0x1U
#define GPIO_SPEED_HIGH     0x2U
#define GPIO_SPEED_VHIGH    0x3U

#define GPIO_PULL_NONE      0x0U
#define GPIO_PULL_UP        0x1U
#define GPIO_PULL_DOWN      0x2U

/* ---------------------------------------------------------------- USART */
typedef struct {
    volatile uint32_t SR;
    volatile uint32_t DR;
    volatile uint32_t BRR;
    volatile uint32_t CR1;
    volatile uint32_t CR2;
    volatile uint32_t CR3;
    volatile uint32_t GTPR;
} usart_regs_t;

#define USART1 ((usart_regs_t *)0x40011000UL)

#define USART_SR_TC     (1UL << 6)
#define USART_SR_TXE    (1UL << 7)

#define USART_CR1_RE    (1UL << 2)
#define USART_CR1_TE    (1UL << 3)
#define USART_CR1_UE    (1UL << 13)

/* ------------------------------------------------------- SYSTICK / 内核 */
#define SYSTICK_BASE    0xE000E010UL
#define SYST_CSR        REG32(SYSTICK_BASE + 0x00U)
#define SYST_RVR        REG32(SYSTICK_BASE + 0x04U)
#define SYST_CVR        REG32(SYSTICK_BASE + 0x08U)

#define SYST_CSR_ENABLE     (1UL << 0)
#define SYST_CSR_TICKINT    (1UL << 1)
#define SYST_CSR_CLKSOURCE  (1UL << 2)

#define SCB_VTOR        REG32(0xE000ED08UL)

static inline void cpu_disable_irq(void) { __asm volatile ("cpsid i" ::: "memory"); }
static inline void cpu_enable_irq(void)  { __asm volatile ("cpsie i" ::: "memory"); }
static inline void cpu_dsb(void)         { __asm volatile ("dsb 0xF" ::: "memory"); }
static inline void cpu_isb(void)         { __asm volatile ("isb 0xF" ::: "memory"); }

#endif /* STM32F4_REGS_H */
