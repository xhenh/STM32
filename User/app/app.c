#include "app.h"
#include "app_weather.h"
#include "app_time.h"
#include "app_settings.h"
#include "bsp_esp8266.h"
#include "bsp_SysTick.h"
#include "stdio.h"
#include "string.h"
#include "stdbool.h"
#include "bsp_pcf8563.h"
#include "stm32f10x_it.h"
#include "oled.h"
#include "bsp_key.h"
#include "ds1302.h"
#include "LED.h"
#include "dht11.h"

/********************************** Global State **********************************/
Page_t          g_page          = PAGE_MAIN;
SettingsMode_t  g_set_mode      = SET_NORMAL;
NetState_t      g_net_state     = NET_OFFLINE;
uint8_t         g_weather_code  = 99;
uint8_t         g_temp_high     = DEFAULT_TEMP_HIGH;
uint8_t         g_temp_low      = DEFAULT_TEMP_LOW;
uint8_t         g_humi_high     = DEFAULT_HUMI_HIGH;
uint8_t         g_humi_low      = DEFAULT_HUMI_LOW;
uint8_t         g_temperature   = 0;
uint8_t         g_humidity      = 0;
char            cStr[1500]      = {0};   /* shared HTTP buffer */
uint32_t        g_ntp_parse_tick = 0;    /* time_i captured when NTP response parsed */

/********************************** SoftRTC **********************************/
static uint32_t g_rtc_last_tick = 0;
uint16_t g_rtc_year = 2026;
uint8_t  g_rtc_mon  = 1;
uint8_t  g_rtc_day  = 1;
uint8_t  g_rtc_hour = 0;
uint8_t  g_rtc_min  = 0;
uint8_t  g_rtc_sec  = 0;
uint8_t  g_rtc_week = 0;

static uint8_t is_leap_year(uint16_t year)
{
    return (year % 4 == 0 && year % 100 != 0) || (year % 400 == 0);
}

static uint8_t days_in_month(uint16_t year, uint8_t month)
{
    const uint8_t days[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    if (month == 2 && is_leap_year(year)) return 29;
    return days[month - 1];
}

void SoftRTC_Sync(uint16_t year, uint8_t mon, uint8_t day,
                  uint8_t hour, uint8_t min, uint8_t sec, uint8_t week)
{
    g_rtc_year = year;
    g_rtc_mon  = mon;
    g_rtc_day  = day;
    g_rtc_hour = hour;
    g_rtc_min  = min;
    g_rtc_sec  = sec;
    g_rtc_week = week;
    g_rtc_last_tick = time_i;
    printf("SoftRTC Sync: %04d-%02d-%02d %02d:%02d:%02d Week%d\r\n",
           year, mon, day, hour, min, sec, week);
}

void SoftRTC_Tick(void)
{
    uint32_t now = time_i;
    while ((now - g_rtc_last_tick) >= 100) {
        g_rtc_last_tick += 100;
        g_rtc_sec++;
        if (g_rtc_sec < 60) continue;
        g_rtc_sec = 0;
        g_rtc_min++;
        if (g_rtc_min < 60) continue;
        g_rtc_min = 0;
        g_rtc_hour++;
        if (g_rtc_hour < 24) continue;
        g_rtc_hour = 0;
        g_rtc_week++;
        if (g_rtc_week >= 7) g_rtc_week = 0;
        g_rtc_day++;
        if (g_rtc_day <= days_in_month(g_rtc_year, g_rtc_mon)) continue;
        g_rtc_day = 1;
        g_rtc_mon++;
        if (g_rtc_mon <= 12) continue;
        g_rtc_mon = 1;
        g_rtc_year++;
    }
}

/********************************** Debug Print **********************************/
static void Dump_Display(void)
{
    printf("[Status] %04d-%02d-%02d %02d:%02d:%02d | Wk%d | WCode:%d | T:%dC H:%d%% | TH[T%d-%d H%d-%d]\r\n",
           g_rtc_year, g_rtc_mon, g_rtc_day, g_rtc_hour, g_rtc_min, g_rtc_sec,
           g_rtc_week, g_weather_code, g_temperature, g_humidity,
           g_temp_low, g_temp_high, g_humi_low, g_humi_high);
}

/********************************** DS1302 Diagnostic **********************************/
static void DS1302_Diagnostic(void)
{
    u8 regs[8];
    u8 sec1, sec2;
    u8 old_val, test_val;

    printf("\r\n========== DS1302 Diagnostic ==========\r\n");
    printf("[1] Read all registers:\r\n");
    regs[0] = DS1302_Read_Byte(ds1302_sec_add);
    regs[1] = DS1302_Read_Byte(ds1302_min_add);
    regs[2] = DS1302_Read_Byte(ds1302_hr_add);
    regs[3] = DS1302_Read_Byte(ds1302_date_add);
    regs[4] = DS1302_Read_Byte(ds1302_month_add);
    regs[5] = DS1302_Read_Byte(ds1302_day_add);
    regs[6] = DS1302_Read_Byte(ds1302_year_add);
    regs[7] = DS1302_Read_Byte(ds1302_control_add);
    printf("   sec=0x%02x min=0x%02x hr=0x%02x date=0x%02x mon=0x%02x day=0x%02x yr=0x%02x ctrl=0x%02x\r\n",
           regs[0], regs[1], regs[2], regs[3], regs[4], regs[5], regs[6], regs[7]);

    printf("[2] Oscillator status (CH bit): ");
    if (regs[0] & 0x80)
        printf("STOPPED (CH=1)\r\n");
    else
        printf("RUNNING (CH=0)\r\n");

    printf("[3] Year register R/W test:\r\n");
    DS1302_Write_Byte(ds1302_control_add, 0x00);
    old_val = DS1302_Read_Byte(ds1302_year_add);
    printf("   Current = 0x%02x (BCD %02x)\r\n", old_val, old_val);
    DS1302_Write_Byte(ds1302_year_add, 0x99);
    test_val = DS1302_Read_Byte(ds1302_year_add);
    printf("   Write 0x99 -> Read = 0x%02x", test_val);
    if (test_val == 0x99)
        printf(" -> R/W OK\r\n");
    else
        printf(" -> R/W FAIL\r\n");
    DS1302_Write_Byte(ds1302_year_add, old_val);
    DS1302_Write_Byte(ds1302_control_add, 0x80);

    printf("[4] Seconds ticking test:\r\n");
    sec1 = DS1302_Read_Byte(ds1302_sec_add) & 0x7f;
    printf("   Read1 = 0x%02x (BCD %02d)\r\n", sec1, (sec1>>4)*10 + (sec1&0x0f));
    Delay_ms(1000);
    sec2 = DS1302_Read_Byte(ds1302_sec_add) & 0x7f;
    printf("   Read2 = 0x%02x (BCD %02d)\r\n", sec2, (sec2>>4)*10 + (sec2&0x0f));
    if (sec1 != sec2)
        printf("   Ticking -> Osc OK\r\n");
    else
        printf("   NOT ticking -> Osc may be stopped\r\n");
    printf("========== DS1302 Diagnostic End ==========\r\n\r\n");
}

/********************************** App_Init() **********************************/
void App_Init(void)
{
    u8 time1[15];

    /* DS1302 init */
    DS1302_Diagnostic();
    DS1302_Write_Byte(ds1302_control_add, 0x00);
    DS1302_Write_Byte(ds1302_year_add, 0x27);
    DS1302_Write_Byte(ds1302_control_add, 0x80);
    DS1302_Get_Time(time1);
    {
        uint16_t y  = 2000 + time1[2]*10 + time1[3];
        uint8_t  mo = time1[4]*10 + time1[5];
        uint8_t  d  = time1[6]*10 + time1[7];
        uint8_t  h  = time1[9]*10 + time1[10];
        uint8_t  mi = time1[11]*10 + time1[12];
        uint8_t  s  = time1[13]*10 + time1[14];
        uint8_t  w  = time1[8];
        SoftRTC_Sync(y, mo, d, h, mi, s, w);
        printf("DS1302 init time: %04d-%02d-%02d %02d:%02d:%02d\r\n", y, mo, d, h, mi, s);
    }

    /* Show static UI, start WiFi connection */
    OLED_Clear();
    Index_Static();
    printf("\r\nDS1302 read done, connecting WiFi...\r\n");

    KEY_Init();
    macESP8266_CH_ENABLE();
    ESP8266_AT_Test();
    ESP8266_Net_Mode_Choose(STA);
    if (ESP8266_JoinAP(WIFI_SSID, WIFI_PASSWORD))
    {
        ESP8266_Enable_MultipleId(DISABLE);
        g_net_state = NET_WIFI_OK;
        printf("\r\nESP8266 connected\r\n");
    }
    else
    {
        g_net_state = NET_WIFI_FAIL;
        printf("\r\nWiFi connect failed, will retry\r\n");
    }
    LED1 = 1;
}

/* ---- apply time compensation after NTP parse ---- */
static void Time_Compensate(uint16_t *year, uint8_t *mon, uint8_t *day,
                            uint8_t *hour, uint8_t *min, uint8_t *sec)
{
    uint32_t elapsed_sec = (time_i - g_ntp_parse_tick) / 100;  /* 10ms tick -> seconds */
    uint32_t total_sec   = elapsed_sec + NTP_FIXED_OFFSET_SEC;
    *sec += (uint8_t)total_sec;
    while (*sec >= 60) { *sec -= 60; (*min)++; }
    while (*min >= 60) { *min -= 60; (*hour)++; }
    while (*hour >= 24) { *hour -= 24; (*day)++; }
    printf("Time compensated: +%lu sec (dynamic +%lu, fixed +%d), now %04d-%02d-%02d %02d:%02d:%02d\r\n",
           total_sec, elapsed_sec, NTP_FIXED_OFFSET_SEC, *year, *mon, *day, *hour, *min, *sec);
}

/* ---- parse BCD setTime[] and sync SoftRTC with compensation ---- */
static void Time_Sync_From_NTP(void)
{
    uint16_t syear = 2000 + ((setTime[0] >> 4) * 10 + (setTime[0] & 0x0F));
    uint8_t  smon  = ((setTime[1] >> 4) * 10 + (setTime[1] & 0x0F));
    uint8_t  sday  = ((setTime[2] >> 4) * 10 + (setTime[2] & 0x0F));
    uint8_t  shour = ((setTime[3] >> 4) * 10 + (setTime[3] & 0x0F));
    uint8_t  smin  = ((setTime[4] >> 4) * 10 + (setTime[4] & 0x0F));
    uint8_t  ssec  = ((setTime[5] >> 4) * 10 + (setTime[5] & 0x0F));

    Time_Compensate(&syear, &smon, &sday, &shour, &smin, &ssec);
    SoftRTC_Sync(syear, smon, sday, shour, smin, ssec, setTime[6]);
    DS1302_Write_Time_8266();
    printf("\r\nNTP sync done, DS1302 updated\r\n");
}

/********************************** App_Run() **********************************/
void App_Run(void)
{
    uint32_t net_retry_tick = 0;
    uint32_t loop_tick      = 0;
    uint8_t  key3_prev      = 1;   /* 1 = not pressed (pull-up) */

    while (1)
    {
        /* ---- KEY3 (PA8): edge-detect toggle main/settings (non-blocking) ---- */
        {
            uint8_t key3_now = (GPIOA->IDR & GPIO_Pin_8) ? 1 : 0;
            if (key3_prev == 1 && key3_now == 0)
            {
                /* debounce: only accept after 50ms quiet */
                static uint32_t key3_debounce = 0;
                if ((time_i - key3_debounce) > 50)
                {
                    key3_debounce = time_i;
                    if (g_page == PAGE_MAIN)
                    {
                        g_page = PAGE_SETTINGS;
                        g_set_mode = SET_NORMAL;
                        OLED_Clear();
                    }
                    else
                    {
                        g_page = PAGE_MAIN;
                        g_set_mode = SET_NORMAL;
                        OLED_Clear();
                        Index_Static();
                        Weather_Display(g_weather_code);   /* redraw cached weather, no re-fetch */
                    }
                    LED1 = 1;
                }
            }
            key3_prev = key3_now;
        }

        /* ---- periodic tasks: run every 200ms (time_i is 10ms units) ---- */
        if ((time_i - loop_tick) < 20) continue;
        loop_tick = time_i;

        /* SoftRTC tick: runs on every page (DS1302 is self-keeping) */
        SoftRTC_Tick();

        /* ===== Main Page ===== */
        if (g_page == PAGE_MAIN)
        {
            /* Network state machine */
            if (g_net_state == NET_WIFI_FAIL && (time_i - net_retry_tick) >= WIFI_RETRY_INTERVAL_TICK)
            {
                net_retry_tick = time_i;
                printf("\r\nRetrying WiFi...\r\n");
                if (ESP8266_JoinAP(WIFI_SSID, WIFI_PASSWORD))
                {
                    ESP8266_Enable_MultipleId(DISABLE);
                    g_net_state = NET_WIFI_OK;
                    printf("\r\nWiFi reconnected, fetching time\r\n");
                }
            }
            if (g_net_state == NET_WIFI_OK)
            {
                g_net_state = NET_TIME_OK;
                if (Time_NetSync() == 0)
                {
                    Time_Sync_From_NTP();
                }
            }
            if (g_net_state == NET_TIME_OK)
            {
                g_net_state = NET_READY;
                Weather_Fetch();
                Weather_Display(g_weather_code);
                printf("\r\nWeather fetch done\r\n");
            }

            /* KEY2: manual refresh time + weather */
            if (Key_Scan(macKEY2_GPIO_PORT, macKEY2_GPIO_PIN) == KEY_ON)
            {
                Time_NetSync();
                Time_Sync_From_NTP();
                Weather_Fetch();
                Weather_Display(g_weather_code);
            }

            /* DHT11 read (for alarm check only, OLED temp shows API weather) */
            DHT11_Read_Data(&g_temperature, &g_humidity);

            /* Weekday display */
            Time_WeekdayDisplay(g_rtc_week);

            /* OLED time display */
            printf("Time: %04d-%02d-%02d %02d:%02d:%02d\r\n",
                   g_rtc_year, g_rtc_mon, g_rtc_day, g_rtc_hour, g_rtc_min, g_rtc_sec);
            Dump_Display();
            OLED_ShowNum(5,  0, g_rtc_year/100,  2, 16);
            OLED_ShowNum(21, 0, g_rtc_year%100,  2, 16);
            OLED_ShowNum(62, 0, g_rtc_mon,       2, 16);
            OLED_ShowNum(99, 0, g_rtc_day,       2, 16);
            OLED_ShowNum(30, 6, g_rtc_hour,      2, 16);
            OLED_ShowNum(59, 6, g_rtc_min,       2, 16);
            OLED_ShowNum(86, 6, g_rtc_sec,       2, 16);

            /* Alarm check */
            if ((g_temperature > g_temp_high || g_temperature < g_temp_low) ||
                (g_humidity    > g_humi_high || g_humidity    < g_humi_low))
            {
                LED1 = ~LED1;
            }
            else
            {
                LED1 = 0;
            }
        }

        /* ===== Settings Page ===== */
        if (g_page == PAGE_SETTINGS)
        {
            Settings_Run();

            if (g_set_mode == SET_NORMAL)
            {
                DHT11_Read_Data(&g_temperature, &g_humidity);
                OLED_ShowCHinese(0,  0, 76);
                OLED_ShowCHinese(16, 0, 78);
                OLED_ShowString(32, 0, ":", 16);
                OLED_ShowNum(48, 0, g_temperature, 2, 16);
                OLED_ShowCHinese(64, 0, 14);

                OLED_ShowCHinese(0,  2, 77);
                OLED_ShowCHinese(16, 2, 78);
                OLED_ShowString(32, 2, ":", 16);
                OLED_ShowNum(48, 2, g_humidity, 2, 16);
                OLED_ShowCHinese(64, 2, 15);

                if ((g_temperature > g_temp_high || g_temperature < g_temp_low) ||
                    (g_humidity    > g_humi_high || g_humidity    < g_humi_low))
                {
                    LED1 = ~LED1;
                }
                else
                {
                    LED1 = 0;
                }
            }
        }
    }
}
