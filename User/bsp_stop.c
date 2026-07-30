#include "bsp_stop.h"
#include "stm32f10x_pwr.h"
#include "bsp_esp8266.h"
#include "bsp_TiMbase.h"
#include "bsp_SysTick.h"
#include "oled.h"
#include "LED.h"
#include "app/app.h"
#include "stdio.h"

void StopMode_Enter(void)
{
    /* ---- 1. Power down peripherals ---- */
    OLED_Clear();
    OLED_Display_Off();
    macESP8266_CH_DISABLE();
    LED1 = 0;

    /* ---- 2. Stop timers ---- */
    SysTick->CTRL &= ~SysTick_CTRL_ENABLE_Msk;
    TIM_Cmd(BASIC_TIM, DISABLE);

    /* ---- 3. Enter Stop mode ---- */
    RCC_APB1PeriphClockCmd(RCC_APB1Periph_PWR, ENABLE);
    PWR_EnterSTOPMode(PWR_Regulator_LowPower, PWR_STOPEntry_WFI);

    /* ================================================================
     * Woke up! Restore clocks and peripherals to previous running state.
     * ================================================================ */

    /* ---- 4. Restore system clock (HSI→HSE+PLL) ---- */
    RCC_HSEConfig(RCC_HSE_ON);
    while (RCC_GetFlagStatus(RCC_FLAG_HSERDY) == RESET);
    RCC_PLLCmd(ENABLE);
    while (RCC_GetFlagStatus(RCC_FLAG_PLLRDY) == RESET);
    RCC_SYSCLKConfig(RCC_SYSCLKSource_PLLCLK);
    while (RCC_GetSYSCLKSource() != 0x08);

    /* ---- 5. Restore timers ---- */
    SysTick->CTRL |= SysTick_CTRL_ENABLE_Msk;
    TIM_Cmd(BASIC_TIM, ENABLE);

    /* ---- 6. Re-init OLED ---- */
    OLED_Init();
    OLED_Clear();

    /* ---- 7. Power ESP8266 back on (WiFi was lost, flag for next REFRESH) ---- */
    macESP8266_CH_ENABLE();
    g_stop_woke_up = 1;   /* RAM preserved, but ESP was power-cycled */

    printf("\r\n=== [STOP] Woke up ===\r\n");
}
