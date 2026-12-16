#include "hal_time.h"
#include "stm32f4_regs.h"

static volatile uint32_t s_ms;

void SysTick_Handler(void)
{
    s_ms++;
}

void hal_time_init(uint32_t sysclk_hz)
{
    SYST_RVR = (sysclk_hz / 1000U) - 1U;   /* 1 ms */
    SYST_CVR = 0;
    SYST_CSR = SYST_CSR_CLKSOURCE | SYST_CSR_TICKINT | SYST_CSR_ENABLE;
}

uint32_t hal_time_ms(void)
{
    return s_ms;
}

void hal_time_delay_ms(uint32_t ms)
{
    const uint32_t start = s_ms;
    while ((uint32_t)(s_ms - start) < ms) { }
}
