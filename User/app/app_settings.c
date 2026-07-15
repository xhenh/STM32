#include "app_settings.h"
#include "app.h"
#include "bsp_SysTick.h"
#include "oled.h"
#include "LED.h"

extern volatile uint32_t time_i;   /* defined in stm32f10x_it.c */

#define KEY0  PAin(5)
#define KEY1  PAin(6)
#define KEY2  PAin(7)
#define KEY3  PAin(8)

/* ---- GPIO init for PA5-PA8 (KEY0-KEY3) ---- */
void KEY_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA, ENABLE);
    GPIO_InitStructure.GPIO_Pin  = GPIO_Pin_5 | GPIO_Pin_6 | GPIO_Pin_7 | GPIO_Pin_8;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IPU;
    GPIO_Init(GPIOA, &GPIO_InitStructure);
}

/* ---- generic threshold adjust helper (non-blocking, edge-detect) ---- */
static void Threshold_Adjust(uint8_t *value, uint8_t max_val)
{
    static uint32_t key1_tick = 0, key2_tick = 0;
    static uint8_t  key1_prev = 1, key2_prev = 1;
    uint8_t key1_now = KEY1 ? 1 : 0;
    uint8_t key2_now = KEY2 ? 1 : 0;

    /* KEY1: increment (falling edge + 50ms debounce) */
    if (key1_prev == 1 && key1_now == 0 && (time_i - key1_tick) > 50)
    {
        key1_tick = time_i;
        if (*value < max_val) (*value)++;
        else *value = 0;
    }
    key1_prev = key1_now;

    /* KEY2: decrement (falling edge + 50ms debounce) */
    if (key2_prev == 1 && key2_now == 0 && (time_i - key2_tick) > 50)
    {
        key2_tick = time_i;
        if (*value > 0) (*value)--;
        else *value = max_val;
    }
    key2_prev = key2_now;
}

/* ---- settings page: mode switch + threshold adjustment (non-blocking) ---- */
void Settings_Run(void)
{
    static uint32_t key0_tick = 0;
    static uint8_t  key0_prev = 1;
    uint8_t key0_now = KEY0 ? 1 : 0;

    /* KEY0: cycle settings mode (falling edge + 50ms debounce) */
    if (key0_prev == 1 && key0_now == 0 && (time_i - key0_tick) > 50)
    {
        key0_tick = time_i;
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
    key0_prev = key0_now;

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
