#include "app_settings.h"
#include "app.h"
#include "bsp_SysTick.h"
#include "oled.h"
#include "LED.h"

extern volatile uint32_t time_i;   /* defined in stm32f10x_it.c */

/* ---- GPIO init for all 5 keys (PA4 IPD, PA5-PA8 IPU) ---- */
void KEY_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA, ENABLE);

    /* PA4: IPD (active high, refresh key) */
    GPIO_InitStructure.GPIO_Pin  = GPIO_Pin_4;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IPD;
    GPIO_Init(GPIOA, &GPIO_InitStructure);

    /* PA5-PA8: IPU (active low) */
    GPIO_InitStructure.GPIO_Pin  = GPIO_Pin_5 | GPIO_Pin_6 | GPIO_Pin_7 | GPIO_Pin_8;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IPU;
    GPIO_Init(GPIOA, &GPIO_InitStructure);
}

/* ---- generic threshold adjust helper (non-blocking, edge-detect) ---- */
static void Threshold_Adjust(uint8_t *value, uint8_t max_val)
{
    static uint32_t key_up_tick = 0, key_down_tick = 0;
    static uint8_t  key_up_prev = 0, key_down_prev = 0;
    uint8_t key_up_now   = KEY_UP_RD;
    uint8_t key_down_now = KEY_DOWN_RD;

    /* KEY_UP: increment (rising edge + 50ms debounce) */
    if (key_up_prev == 0 && key_up_now == 1 && (time_i - key_up_tick) > 50)
    {
        key_up_tick = time_i;
        if (*value < max_val) (*value)++;
        else *value = 0;
    }
    key_up_prev = key_up_now;

    /* KEY_DOWN: decrement (rising edge + 50ms debounce) */
    if (key_down_prev == 0 && key_down_now == 1 && (time_i - key_down_tick) > 50)
    {
        key_down_tick = time_i;
        if (*value > 0) (*value)--;
        else *value = max_val;
    }
    key_down_prev = key_down_now;
}

/* ---- settings page: mode switch + threshold adjustment (non-blocking) ---- */
void Settings_Run(void)
{
    static uint32_t key_set_tick = 0;
    static uint8_t  key_set_prev = 0;
    uint8_t key_set_now = KEY_SET_RD;

    /* KEY_SET: cycle settings mode (rising edge + 50ms debounce) */
    if (key_set_prev == 0 && key_set_now == 1 && (time_i - key_set_tick) > 50)
    {
        key_set_tick = time_i;
        g_set_mode = (SettingsMode_t)((g_set_mode + 1) % 5);  /* 0→1→2→3→4→0 */
        switch (g_set_mode) {
            case SET_NORMAL:
                OLED_ShowString(112, 2, " ", 16);
                break;
            case SET_TEMP_H:
                LED1 = 1;
                OLED_ShowString(112, 0, "H", 16);
                break;
            case SET_TEMP_L:
                OLED_ShowString(112, 0, "L", 16);
                break;
            case SET_HUMI_H:
                OLED_ShowString(112, 2, "H", 16);
                OLED_ShowString(112, 0, " ", 16);
                break;
            case SET_HUMI_L:
                OLED_ShowString(112, 2, "L", 16);
                break;
            default: break;
        }
    }
    key_set_prev = key_set_now;

    /* adjust current threshold value */
    switch (g_set_mode) {
        case SET_TEMP_H:
            Threshold_Adjust(&g_temp_high, 99);
            OLED_ShowNum(48, 0, g_temp_high, 2, 16);
            break;
        case SET_TEMP_L:
            Threshold_Adjust(&g_temp_low, 99);
            OLED_ShowNum(48, 0, g_temp_low, 2, 16);
            break;
        case SET_HUMI_H:
            Threshold_Adjust(&g_humi_high, 99);
            OLED_ShowNum(48, 2, g_humi_high, 2, 16);
            break;
        case SET_HUMI_L:
            Threshold_Adjust(&g_humi_low, 99);
            OLED_ShowNum(48, 2, g_humi_low, 2, 16);
            break;
        default: break;  /* SET_NORMAL: live display handled by app.c */
    }
}
