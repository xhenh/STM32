#include "bsp_stop.h"
#include "stm32f10x_pwr.h"
#include "bsp_esp8266.h"
#include "bsp_TiMbase.h"
#include "bsp_SysTick.h"
#include "oled.h"
#include "LED.h"
#include "app/app.h"
#include "app/app_net.h"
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

    /* ---- 3. Enter Stop mode (HSI auto-selected, HSE/PLL off) ---- */
    RCC_APB1PeriphClockCmd(RCC_APB1Periph_PWR, ENABLE);
    PWR_EnterSTOPMode(PWR_Regulator_LowPower, PWR_STOPEntry_WFI);

    /* ================================================================
     * Woke up! System clock is HSI (8MHz). Restore HSE + PLL → 72MHz.
     * ================================================================ */

    /* ---- 4. Restore HSE + PLL system clock ---- */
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

    /* ---- 7. Re-init ESP8266 ---- */
    macESP8266_CH_ENABLE();
    Delay_ms(500);
    ESP8266_Init();
    macESP8266_Usart("+++");
    Delay_ms(1500);
    ESP8266_AT_Test();
    ESP8266_Net_Mode_Choose(STA);

    /* ---- 8. Reset network state for reconnection ---- */
    g_net_state = NET_WIFI_PENDING;
    NetTask_Init();

    LED1 = 1;
    printf("\r\n=== [STOP] Woke up, peripherals restored ===\r\n");
}
