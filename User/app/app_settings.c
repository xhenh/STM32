#include "app_settings.h"
#include "app.h"
#include "bsp_SysTick.h"
#include "oled.h"
#include "LED.h"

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

/* ---- generic threshold adjust helper ---- */
static void Threshold_Adjust(uint8_t *value, uint8_t max_val)
{
    if (!KEY1) {
        Delay_us(100000);
        if (!KEY1) {
            if (*value < max_val) (*value)++;
            else *value = 0;
        }
    }
    if (!KEY2) {
        Delay_us(100000);
        if (!KEY2) {
            if (*value > 0) (*value)--;
            else *value = max_val;
        }
    }
}

/* ---- settings page: mode switch + threshold adjustment ---- */
void Settings_Run(void)
{
    /* KEY0: cycle settings mode */
    if (!KEY0) {
        while (!KEY0);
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
