#include "app_time.h"
#include "app.h"
#include "app_weather.h"
#include "bsp_esp8266.h"
#include "bsp_SysTick.h"
#include "stdio.h"
#include "string.h"
#include "oled.h"
#include "ds1302.h"

extern char cStr[1500];    /* buffer shared with app_weather, defined in app.c */
extern u8   setTime[7];    /* BCD time array, defined in ds1302.c */
extern volatile uint32_t time_i;          /* defined in stm32f10x_it.c */
extern uint32_t g_ntp_parse_tick;         /* defined in app.c */

/* ---- helper: hex char to decimal ---- */
char c2d(uint8_t c)
{
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'f') return 10 + c - 'a';
    if (c >= 'A' && c <= 'F') return 10 + c - 'A';
    return (char)c;
}

/* ---- helper: string to integer with given base ---- */
uint16_t atoi16(char *str, uint16_t base)
{
    unsigned int num = 0;
    while (*str != 0)
        num = num * base + c2d(*str++);
    return num;
}

/* ---- weekday index lookup: 0=Sun, 1=Mon, ..., 6=Sat ---- */
static const uint8_t weekday_idx[] = {13, 7, 8, 9, 10, 11, 12};

/* ---- display weekday + weather temperature on OLED ---- */
void Time_WeekdayDisplay(uint8_t week)
{
    uint8_t idx;

    if (week > 6) week = 0;
    idx = weekday_idx[week];

    OLED_ShowCHinese(112, 4, idx);
    OLED_ShowNum(95, 2, (uint8_t)g_weather_temp, 2, 16);
    OLED_ShowCHinese(112, 2, 14);  /* ℃ symbol */
}

/* ---- network time sync via NTP API ---- */
uint8_t Time_NetSync(void)
{
    uint8_t link_retry = 0;
    uint8_t us_retry   = 0;
    uint8_t http_retry = 0;
    uint8_t success    = 0;
    char    tmp[3];

    /* TCP connect */
    while (!ESP8266_Link_Server(enumTCP, TIME_API_HOST, TIME_API_PORT, Single_ID_0))
    {
        if (++link_retry >= TCP_LINK_RETRY_MAX) break;
        Delay_ms(1000);
    }
    if (link_retry >= TCP_LINK_RETRY_MAX)
    {
        printf("\r\nTime TCP connect failed\r\n");
        return 1;
    }

    /* Enter transparent mode */
    while (!ESP8266_UnvarnishSend())
    {
        if (++us_retry >= UNVARNISH_RETRY_MAX) break;
        Delay_ms(500);
    }
    if (us_retry >= UNVARNISH_RETRY_MAX)
    {
        printf("\r\nTime transparent mode failed\r\n");
        ESP8266_Cmd("AT+CIPCLOSE", "OK", 0, 50);
        return 1;
    }

    /* Send HTTP GET */
    while (!success)
    {
        sprintf(cStr, "GET %s\n", TIME_API_PATH);
        ESP8266_SendString(ENABLE, cStr, 0, Single_ID_0);
        Delay_ms(200);
        printf("\r\n%s\r\n", strEsp8266_Fram_Record.Data_RX_BUF);
        if (strstr(strEsp8266_Fram_Record.Data_RX_BUF, "week_4"))
            success = 1;
        if (++http_retry >= HTTP_RETRY_MAX)
        {
            printf("\r\nTime HTTP retry exhausted\r\n");
            break;
        }
    }

    if (success)
    {
        char   *resp = strEsp8266_Fram_Record.Data_RX_BUF;
        char   *pdt, *pw;
        uint8_t w;

        /* capture tick for time compensation */
        g_ntp_parse_tick = time_i;

        /* Parse "datetime_1":"2026-07-10 01:40:04" */
        pdt = strstr(resp, "\"datetime_1\":\"");
        if (pdt)
        {
            pdt += 14;

            tmp[0] = pdt[2]; tmp[1] = pdt[3]; tmp[2] = 0;
            setTime[0] = atoi16(tmp, 16);
            tmp[0] = pdt[5]; tmp[1] = pdt[6]; tmp[2] = 0;
            setTime[1] = atoi16(tmp, 16);
            tmp[0] = pdt[8]; tmp[1] = pdt[9]; tmp[2] = 0;
            setTime[2] = atoi16(tmp, 16);
            tmp[0] = pdt[11]; tmp[1] = pdt[12]; tmp[2] = 0;
            setTime[3] = atoi16(tmp, 16);
            tmp[0] = pdt[14]; tmp[1] = pdt[15]; tmp[2] = 0;
            setTime[4] = atoi16(tmp, 16);
            tmp[0] = pdt[17]; tmp[1] = pdt[18]; tmp[2] = 0;
            setTime[5] = atoi16(tmp, 16);

            printf("\r\nNTP time: %c%c%c%c-%c%c-%c%c %c%c:%c%c:%c%c\r\n",
                   pdt[0],pdt[1],pdt[2],pdt[3],pdt[5],pdt[6],pdt[8],pdt[9],
                   pdt[11],pdt[12],pdt[14],pdt[15],pdt[17],pdt[18]);
        }

        /* Parse "week_1":" (1=Mon ... 7=Sun) */
        pw = strstr(resp, "\"week_1\":\"");
        if (pw)
        {
            pw += 10;
            w = pw[0] - '0';
            if (w >= 7) w = 0;  /* DS1302: 0=Sun */
            setTime[6] = w;
        }
    }

    strEsp8266_Fram_Record.InfBit.FramLength = 0;
    memset(strEsp8266_Fram_Record.Data_RX_BUF, 0, sizeof(strEsp8266_Fram_Record.Data_RX_BUF));
    memset(cStr, 0, 1500);

    ESP8266_ExitUnvarnishSend();
    ESP8266_Cmd("AT+CIPCLOSE", "OK", 0, 50);

    return success ? 0 : 1;
}
