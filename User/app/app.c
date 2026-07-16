#include "app.h"
#include "app_weather.h"
#include "app_time.h"
#include "app_settings.h"
#include "app_net.h"
#include "bsp_esp8266.h"
#include "bsp_SysTick.h"
#include "stdio.h"
#include "string.h"
#include "stdbool.h"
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

/********************************** DS1302 RTC (hardware clock — absolute authority) **********************************/
uint16_t g_rtc_year = 2000;
uint8_t  g_rtc_mon  = 1;
uint8_t  g_rtc_day  = 1;
uint8_t  g_rtc_hour = 0;
uint8_t  g_rtc_min  = 0;
uint8_t  g_rtc_sec  = 0;
uint8_t  g_rtc_week = 0;
uint8_t  g_rtc_valid = 0;   /* set to 1 after first successful NTP write to DS1302 */

/* Read DS1302 → g_rtc_*, once per second (DS1302 updates at 1Hz, no point reading faster) */
void RTC_Update(void)
{
    static uint32_t last_tick = 0;
    u8 buf[8];

    /* gate: only read once per second (time_i = 10ms units) */
    if ((time_i - last_tick) < 100) return;
    last_tick = time_i;

    /* Read DS1302 via 8 single-byte reads */
    if (!DS1302_Read_All(buf)) {
        static u8 fail_reported = 0;
        if (!fail_reported) {
            printf("[RTC] DS1302 read FAILED (invalid BCD data)\r\n");
            fail_reported = 1;
        }
        return;
    }

    g_rtc_year = 2000 + ((buf[BUF_YR] >> 4) * 10 + (buf[BUF_YR] & 0x0F));
    g_rtc_mon  = (buf[BUF_MON] >> 4) * 10 + (buf[BUF_MON] & 0x0F);
    g_rtc_day  = (buf[BUF_DATE] >> 4) * 10 + (buf[BUF_DATE] & 0x0F);
    g_rtc_hour = (buf[BUF_HR] >> 4) * 10 + (buf[BUF_HR] & 0x0F);
    g_rtc_min  = (buf[BUF_MIN] >> 4) * 10 + (buf[BUF_MIN] & 0x0F);
    g_rtc_sec  = (buf[BUF_SEC] >> 4) * 10 + (buf[BUF_SEC] & 0x0F);
    g_rtc_week = buf[BUF_DAY] & 0x07;
}

/* Debug: print display state — only when data actually changes */
static void Dump_Display(void)
{
    static uint8_t  prev_sec  = 0xFF;
    static uint8_t  prev_min  = 0xFF;
    static uint8_t  prev_code = 0xFF;
    static uint8_t  prev_temp = 0xFF;
    static uint8_t  prev_humi = 0xFF;
    static uint8_t  prev_valid = 0xFF;

    /* humidity: only trigger on +/- 2% change to avoid 83<->84 noise */
    if (prev_sec  == g_rtc_sec    &&
        prev_min  == g_rtc_min    &&
        prev_code == g_weather_code &&
        prev_temp == g_temperature &&
        (g_humidity <= prev_humi + 2 && g_humidity + 2 >= prev_humi) &&
        prev_valid == g_rtc_valid)
        return;

    prev_sec  = g_rtc_sec;
    prev_min  = g_rtc_min;
    prev_code = g_weather_code;
    prev_temp = g_temperature;
    prev_humi = g_humidity;
    prev_valid = g_rtc_valid;

    printf("[RTC] %04d-%02d-%02d %02d:%02d:%02d Wk%d | WCode:%d T:%dC H:%d%% | v=%d\r\n",
           g_rtc_year, g_rtc_mon, g_rtc_day,
           g_rtc_hour, g_rtc_min, g_rtc_sec, g_rtc_week,
           g_weather_code, g_temperature, g_humidity,
           g_rtc_valid);
}

/********************************** DS1302 Diagnostic **********************************/
static void DS1302_Diagnostic(void)
{
    u8 regs[8], burst[8];
    u8 sec1, sec2;
    u8 old_val, test_val;
    u8 i;

    printf("\r\n========== DS1302 Comprehensive Diagnostic ==========\r\n");

    /* ---- Test A: Burst mode read ---- */
    printf("[A] Burst mode read (0xFF cmd, 1 RST pulse):\r\n");
    if (DS1302_Read_Burst(burst)) {
        printf("    sec=0x%02x min=0x%02x hr=0x%02x date=0x%02x\r\n",
               burst[0], burst[1], burst[2], burst[3]);
        printf("    mon=0x%02x day=0x%02x yr=0x%02x ctrl=0x%02x -> VALID BCD\r\n",
               burst[4], burst[5], burst[6], burst[7]);
    } else {
        printf("    Burst read returned INVALID BCD data\r\n");
        printf("    Raw: 0x%02x 0x%02x 0x%02x 0x%02x 0x%02x 0x%02x 0x%02x 0x%02x\r\n",
               burst[0], burst[1], burst[2], burst[3],
               burst[4], burst[5], burst[6], burst[7]);
    }

    /* ---- Test B: Single-byte mode read (8 RST pulses) ---- */
    printf("[B] Single-byte read (8 separate RST pulses):\r\n");
    regs[0] = DS1302_Read_Byte(ds1302_sec_add);
    regs[1] = DS1302_Read_Byte(ds1302_min_add);
    regs[2] = DS1302_Read_Byte(ds1302_hr_add);
    regs[3] = DS1302_Read_Byte(ds1302_date_add);
    regs[4] = DS1302_Read_Byte(ds1302_month_add);
    regs[5] = DS1302_Read_Byte(ds1302_day_add);
    regs[6] = DS1302_Read_Byte(ds1302_year_add);
    regs[7] = DS1302_Read_Byte(ds1302_control_add);
    printf("    sec=0x%02x min=0x%02x hr=0x%02x date=0x%02x\r\n",
           regs[0], regs[1], regs[2], regs[3]);
    printf("    mon=0x%02x day=0x%02x yr=0x%02x ctrl=0x%02x\r\n",
           regs[4], regs[5], regs[6], regs[7]);

    /* compare Burst vs single-byte */
    printf("    -> Burst vs Single-byte match: ");
    for (i = 0; i < 8; i++) {
        if (burst[i] != regs[i]) break;
    }
    if (i == 8) printf("YES (all 8 regs identical)\r\n");
    else        printf("NO (diff at reg %d: Burst=0x%02x Single=0x%02x)\r\n", i, burst[i], regs[i]);

    /* ---- Test C: Oscillator status ---- */
    printf("[C] Oscillator: ");
    if (regs[0] & 0x80)
        printf("STOPPED (CH=1)\r\n");
    else
        printf("RUNNING (CH=0)\r\n");

    /* ---- Test D: Single-byte R/W test on each writable register ---- */
    printf("[D] Single-byte write/read per register:\r\n");
    /* temporarily disable WP */
    DS1302_Write_Byte(ds1302_control_add, 0x00);

    /* test year */
    old_val = DS1302_Read_Byte(ds1302_year_add);
    DS1302_Write_Byte(ds1302_year_add, 0x99);
    test_val = DS1302_Read_Byte(ds1302_year_add);
    printf("    yr:  write 0x99 -> read 0x%02x %s\r\n", test_val, (test_val==0x99)?"OK":"FAIL");
    DS1302_Write_Byte(ds1302_year_add, old_val);

    /* test date */
    old_val = DS1302_Read_Byte(ds1302_date_add);
    DS1302_Write_Byte(ds1302_date_add, 0x88);
    test_val = DS1302_Read_Byte(ds1302_date_add);
    printf("    date: write 0x88 -> read 0x%02x %s\r\n", test_val, (test_val==0x88)?"OK":"FAIL");
    DS1302_Write_Byte(ds1302_date_add, old_val);

    /* test ctrl */
    DS1302_Write_Byte(ds1302_control_add, 0x80);
    test_val = DS1302_Read_Byte(ds1302_control_add);
    printf("    ctrl: write 0x80 -> read 0x%02x (expect 0x80) ", test_val);
    printf("%s\r\n", (test_val==0x80)?"WP WORKS":"WP BUG?");

    /* ---- Test E: Continuous Burst read stability ---- */
    printf("[E] Burst read stability (5 reads, 200ms apart):\r\n");
    for (i = 0; i < 5; i++) {
        u8 tmp[8];
        u8 ok = DS1302_Read_Burst(tmp);
        printf("    #%d: sec=0x%02x min=0x%02x hr=0x%02x date=0x%02x mon=0x%02x day=0x%02x yr=0x%02x ctrl=0x%02x %s\r\n",
                i+1, tmp[0], tmp[1], tmp[2], tmp[3], tmp[4], tmp[5], tmp[6], tmp[7],
                ok ? "OK" : "INVALID");
         Delay_ms(200);
    }

    /* ---- Test F: Ticking test (Burst mode) ---- */
    printf("[F] Seconds ticking test (Burst mode, 1s apart):\r\n");
    DS1302_Read_Burst(burst);
    sec1 = burst[0] & 0x7F;
    printf("    Read1 = 0x%02x (BCD %02d)\r\n", sec1, (sec1>>4)*10 + (sec1&0x0f));
    Delay_ms(1000);
    DS1302_Read_Burst(burst);
    sec2 = burst[0] & 0x7F;
    printf("    Read2 = 0x%02x (BCD %02d)\r\n", sec2, (sec2>>4)*10 + (sec2&0x0f));
    if (sec1 != sec2 && sec2 > sec1)
        printf("    Ticking OK (+%d sec in 1s)\r\n", sec2 - sec1);
    else if (sec1 != sec2 && sec1 > sec2)
        printf("    Ticking BUT went backwards (%d -> %d)\r\n", sec1, sec2);
    else
        printf("    NOT ticking (same value)\r\n");

    printf("========== DS1302 Diagnostic End ==========\r\n\r\n");
}

/********************************** App_Init() **********************************/
void App_Init(void)
{
    u8 buf[8];

    printf("\r\n=== [APP] App_Init start ===\r\n");

    /* Step 1: DS1302 init — read existing time */
    DS1302_Diagnostic();
    /* Read does not need WP disabled. DS1302 diagnostic already restored WP to 0x80. */
    if (DS1302_Read_All(buf)) {
        uint16_t y  = 2000 + ((buf[BUF_YR] >> 4) * 10 + (buf[BUF_YR] & 0x0F));
        uint8_t  mo = (buf[BUF_MON] >> 4) * 10 + (buf[BUF_MON] & 0x0F);
        uint8_t  d  = (buf[BUF_DATE] >> 4) * 10 + (buf[BUF_DATE] & 0x0F);
        uint8_t  h  = (buf[BUF_HR] >> 4) * 10 + (buf[BUF_HR] & 0x0F);
        uint8_t  mi = (buf[BUF_MIN] >> 4) * 10 + (buf[BUF_MIN] & 0x0F);
        uint8_t  s  = (buf[BUF_SEC] >> 4) * 10 + (buf[BUF_SEC] & 0x0F);
        uint8_t  w  = buf[BUF_DAY] & 0x07;

        /* check if DS1302 has valid data (ever been NTP-synced) */
        if (mo >= 1 && mo <= 12 && d >= 1 && d <= 31 && y >= 2024) {
            g_rtc_year  = y;  g_rtc_mon = mo; g_rtc_day = d;
            g_rtc_hour  = h;  g_rtc_min = mi; g_rtc_sec = s;
            g_rtc_week  = w;  g_rtc_valid = 1;
            printf("[RTC] DS1302 boot: %04d-%02d-%02d %02d:%02d:%02d Wk%d (VALID)\r\n",
                   y, mo, d, h, mi, s, w);
        } else {
            printf("[RTC] DS1302 boot: %04d-%02d-%02d %02d:%02d:%02d Wk%d (INVALID)\r\n",
                   y, mo, d, h, mi, s, w);
        }
    }
    /* DS1302 diagnostic already restored WP to 0x80. Our read did not disable WP. */

    /* Step 2: Show main page — time area shows "----" if not synced */
    OLED_Clear();
    Index_Static();
    if (!g_rtc_valid) {
        /* indicate DS1302 not synced: show dashes in time area */
        OLED_ShowString(5,  0, "----", 16);
        OLED_ShowString(62, 0, "--",   16);
        OLED_ShowString(99, 0, "--",   16);
        OLED_ShowString(30, 6, "--:--:--", 16);
        printf("[RTC] OLED: showing '----' (DS1302 not synced)\r\n");
    }
    printf("[APP] Index_Static done, starting network...\r\n");

    /* Step 3: Init keys and ESP8266 */
    KEY_Init();
    macESP8266_CH_ENABLE();

    /* Force exit transparent mode */
    macESP8266_Usart("+++");
    Delay_ms(1500);
    printf("[NET] +++ sent to exit transparent mode\r\n");

    ESP8266_AT_Test();
    ESP8266_Net_Mode_Choose(STA);
    g_net_state = NET_WIFI_PENDING;
    printf("[NET] Init done, state=%d (NET_WIFI_PENDING)\r\n", g_net_state);
    LED1 = 1;
}

/********************************** App_Run() **********************************/
void App_Run(void)
{
    uint32_t loop_tick      = 0;
    uint8_t  key_page_prev  = 0;   /* 0 = not pressed (normalized _RD macro) */

    NetTask_Init();

    while (1)
    {
        /* ---- KEY_PAGE (PA8): edge-detect toggle main/settings (non-blocking) ---- */
        {
            uint8_t key_page_now = KEY_PAGE_RD;
            if (key_page_prev == 0 && key_page_now == 1)
            {
                static uint32_t key_page_db = 0;
                if ((time_i - key_page_db) > 50)
                {
                    key_page_db = time_i;
                    if (g_page == PAGE_MAIN)
                    {
                        g_page = PAGE_SETTINGS;
                        g_set_mode = SET_NORMAL;
                        OLED_Clear();
                        printf("[KEY] PAGE -> SETTINGS\r\n");
                    }
                    else
                    {
                        g_page = PAGE_MAIN;
                        g_set_mode = SET_NORMAL;
                        OLED_Clear();
                        Index_Static();
                        Weather_Display(g_weather_code);
                        printf("[KEY] PAGE -> MAIN\r\n");
                    }
                    LED1 = 1;
                }
            }
            key_page_prev = key_page_now;
        }

        /* ---- periodic tasks: run every 200ms (time_i is 10ms units) ---- */
        if ((time_i - loop_tick) < 20) continue;
        loop_tick = time_i;

        /* DS1302 RTC: read hardware clock via Burst (once per second internally) */
        RTC_Update();

        /* Network background task: advance one step per tick */
        NetTask_Run();

        /* ===== Main Page ===== */
        if (g_page == PAGE_MAIN)
        {
            /* KEY_REFRESH: trigger background time+weather refresh (non-blocking) */
            {
                static uint8_t key_refresh_prev = 0;
                uint8_t key_refresh_now = KEY_REFRESH_RD;
                if (key_refresh_prev == 0 && key_refresh_now == 1)
                {
                    static uint32_t key_refresh_db = 0;
                    if ((time_i - key_refresh_db) > 50) {
                        key_refresh_db = time_i;
                        g_net_manual_trigger = 1;
                        printf("[KEY] REFRESH pressed, trigger net sync\r\n");
                    }
                }
                key_refresh_prev = key_refresh_now;
            }

            /* DHT11 read (for alarm check only, OLED temp shows API weather) */
            DHT11_Read_Data(&g_temperature, &g_humidity);

            /* Weekday + weather temp display */
            Time_WeekdayDisplay(g_rtc_week);

            /* OLED time display: show dashes if DS1302 never synced */
            Dump_Display();
            if (g_rtc_valid)
            {
                OLED_ShowNum(5,  0, g_rtc_year/100,  2, 16);
                OLED_ShowNum(21, 0, g_rtc_year%100,  2, 16);
                OLED_ShowNum(62, 0, g_rtc_mon,       2, 16);
                OLED_ShowNum(99, 0, g_rtc_day,       2, 16);
                OLED_ShowNum(30, 6, g_rtc_hour,      2, 16);
                OLED_ShowNum(59, 6, g_rtc_min,       2, 16);
                OLED_ShowNum(86, 6, g_rtc_sec,       2, 16);
            }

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
