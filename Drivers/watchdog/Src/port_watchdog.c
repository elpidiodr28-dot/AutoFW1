#include "port_watchdog.h"
#include "main.h"

#define IWDG_START_KEY 0xCCCCU
#define IWDG_WRITE_KEY 0x5555U
#define IWDG_RELOAD_KEY 0xAAAAU
#define IWDG_TIMEOUT_MS 20U
#define IWDG_RESET_FLAGS (RCC_CSR_PINRSTF | RCC_CSR_PORRSTF | RCC_CSR_SFTRSTF | \
                         RCC_CSR_IWDGRSTF | RCC_CSR_WWDGRSTF | RCC_CSR_LPWRRSTF)

watchdog_reset_t port_watchdog_take_reset(void)
{
    const uint32_t flags = RCC->CSR & IWDG_RESET_FLAGS;
    RCC->CSR |= RCC_CSR_RMVF;
    return (watchdog_reset_t){flags, (flags & RCC_CSR_IWDGRSTF) != 0U};
}

driver_status_t port_watchdog_init(void)
{
    RCC->CSR |= RCC_CSR_LSION;
    uint32_t started = HAL_GetTick();
    while (!(RCC->CSR & RCC_CSR_LSIRDY)) {
        if (HAL_GetTick() - started >= IWDG_TIMEOUT_MS) return DRIVER_TIMEOUT;
    }

    /* In debug, pausing the CPU must not trigger an unrelated IWDG reset. */
    DBGMCU->CR |= DBGMCU_CR_DBG_IWDG_STOP;
    IWDG->KR = IWDG_START_KEY;
    IWDG->KR = IWDG_WRITE_KEY;
    IWDG->PR = IWDG_PR_PR_2; /* LSI divided by 64. */
    IWDG->RLR = 624U;        /* 1 s nominal with 40 kHz LSI. */

    started = HAL_GetTick();
    while (IWDG->SR & (IWDG_SR_PVU | IWDG_SR_RVU)) {
        if (HAL_GetTick() - started >= IWDG_TIMEOUT_MS) return DRIVER_TIMEOUT;
    }
    return port_watchdog_refresh();
}

driver_status_t port_watchdog_refresh(void)
{
    IWDG->KR = IWDG_RELOAD_KEY;
    return DRIVER_OK;
}
