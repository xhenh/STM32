#include "app_weather.h"
#include "app.h"
#include "bsp_esp8266.h"
#include "bsp_SysTick.h"
#include "stdio.h"
#include "string.h"
#include "oled.h"

int8_t g_weather_temp = 0;

/* Weather code -> Chinese character index lookup table */
/* Each entry: 4 char indices, 0xFF = not displayed */
typedef struct {
    uint8_t idx[4];
} WeatherEntry_t;

static const WeatherEntry_t weather_table[] = {
    { {22, 23, 23, 23} },   /* 0: 晴 */
    { {22, 23, 23, 0xFF} }, /* 1: 晴 */
    { {22, 23, 23, 0xFF} }, /* 2: 晴 */
    { {22, 23, 23, 0xFF} }, /* 3: 晴 */
    { {19, 20, 23, 0xFF} }, /* 4: 多云 */
    { {22, 24, 19, 20} },   /* 5: 晴间多云 */
    { {22, 24, 19, 20} },   /* 6: 晴间多云 */
    { {25, 26, 19, 20} },   /* 7: 大部多云 */
    { {25, 26, 19, 20} },   /* 8: 大部多云 */
    { {27, 23, 23, 0xFF} }, /* 9: 阴 */
    { {28, 29, 23, 0xFF} }, /* 10: 阵雨 */
    { {30, 28, 29, 0xFF} }, /* 11: 雷阵雨 */
    { {30, 28, 29, 31} },   /* 12: 雷阵雨伴有冰雹 */
    { {33, 29, 23, 0xFF} }, /* 13: 小雨 */
    { {34, 29, 23, 0xFF} }, /* 14: 中雨 */
    { {25, 29, 23, 0xFF} }, /* 15: 大雨 */
    { {35, 29, 23, 0xFF} }, /* 16: 暴雨 */
    { {25, 35, 29, 0xFF} }, /* 17: 大暴雨 */
    { {36, 25, 35, 29} },   /* 18: 特大暴雨 */
    { {37, 29, 23, 0xFF} }, /* 19: 冻雨 */
    { {29, 38, 39, 0xFF} }, /* 20: 雨夹雪 */
    { {28, 39, 23, 0xFF} }, /* 21: 阵雪 */
    { {33, 39, 23, 0xFF} }, /* 22: 小雪 */
    { {34, 39, 23, 0xFF} }, /* 23: 中雪 */
    { {25, 39, 23, 0xFF} }, /* 24: 大雪 */
    { {35, 39, 23, 0xFF} }, /* 25: 暴雪 */
    { {40, 41, 23, 0xFF} }, /* 26: 浮尘 */
    { {42, 43, 23, 0xFF} }, /* 27: 扬沙 */
    { {43, 41, 35, 0xFF} }, /* 28: 沙尘暴 */
    { {44, 43, 41, 0xFF} }, /* 29: 强沙尘暴 */
    { {45, 23, 23, 0xFF} }, /* 30: 雾 */
    { {46, 23, 23, 0xFF} }, /* 31: 霾 */
    { {47, 23, 23, 0xFF} }, /* 32: 风 */
    { {25, 47, 23, 0xFF} }, /* 33: 大风 */
    { {48, 47, 23, 0xFF} }, /* 34: 小风 */
    { {49, 50, 47, 35} },   /* 35: 热带风暴 */
    { {51, 52, 47, 0xFF} }, /* 36: 飓风 */
    { {53, 23, 23, 0xFF} }, /* 37: 冷 */
    { {49, 23, 23, 0xFF} }, /* 38: 热 */
    { {54, 55, 23, 0xFF} }, /* default: 未知 */
};

#define WEATHER_TABLE_SIZE   (sizeof(weather_table) / sizeof(weather_table[0]))

void Weather_Display(uint8_t code)
{
    const WeatherEntry_t *entry;
    uint8_t i;

    if (code >= (WEATHER_TABLE_SIZE - 1))
        code = WEATHER_TABLE_SIZE - 1;  /* use default entry */

    entry = &weather_table[code];
    for (i = 0; i < 4; i++) {
        if (entry->idx[i] != 0xFF)
            OLED_ShowCHinese(2 + i * 16, 4, entry->idx[i]);
    }
}

uint8_t Weather_Fetch(void)
{
    uint8_t link_retry = 0;
    uint8_t us_retry = 0;
    uint8_t http_retry = 0;
    char weather_flag = 1;
    extern char cStr[1500];  /* buffer shared with app_time, defined in app.c */

    /* TCP connect */
    while (!ESP8266_Link_Server(enumTCP, WEATHER_API_HOST, WEATHER_API_PORT, Single_ID_0))
    {
        if (++link_retry >= 5) break;
        Delay_ms(1000);
    }
    if (link_retry >= 5) {
        printf("\r\nWeather TCP connect failed\r\n");
        return 1;
    }

    /* Enter transparent mode */
    while (!ESP8266_UnvarnishSend())
    {
        if (++us_retry >= 5) break;
        Delay_ms(500);
    }
    if (us_retry >= 5) {
        printf("\r\nWeather transparent mode failed\r\n");
        ESP8266_Cmd("AT+CIPCLOSE", "OK", 0, 50);
        return 1;
    }

    /* Send HTTP GET */
    while (weather_flag)
    {
        sprintf(cStr, "GET %s\n", WEATHER_API_PATH);
        ESP8266_SendString(ENABLE, cStr, 0, Single_ID_0);
        Delay_ms(200);
        printf("\r\n%s\r\n", strEsp8266_Fram_Record.Data_RX_BUF);
        if (strstr(strEsp8266_Fram_Record.Data_RX_BUF, "last_update"))
            weather_flag = 0;
        if (++http_retry >= HTTP_RETRY_MAX) {
            printf("\r\nWeather HTTP retry exhausted\r\n");
            break;
        }
    }

    if (weather_flag == 0)
    {
        char *resp = strEsp8266_Fram_Record.Data_RX_BUF;

        /* Parse weather code */
        char *pc = strstr(resp, "\"code\":\"");
        if (pc) {
            pc += 8;
            g_weather_code = 0;
            while (*pc >= '0' && *pc <= '9') {
                g_weather_code = g_weather_code * 10 + (*pc - '0');
                pc++;
            }
            printf("Weather code: %d\r\n", g_weather_code);
        } else {
            printf("\r\nWeather code not found\r\n");
        }

        /* Parse weather temperature */
        pc = strstr(resp, "\"temperature\":\"");
        if (pc) {
            pc += 15;
            g_weather_temp = 0;
            while (*pc >= '0' && *pc <= '9') {
                g_weather_temp = g_weather_temp * 10 + (*pc - '0');
                pc++;
            }
            printf("Weather temp: %dC\r\n", g_weather_temp);
        } else {
            printf("\r\nWeather temperature not found\r\n");
        }
    }

    strEsp8266_Fram_Record.InfBit.FramLength = 0;
    memset(strEsp8266_Fram_Record.Data_RX_BUF, 0, sizeof(strEsp8266_Fram_Record.Data_RX_BUF));
    memset(cStr, 0, 1500);

    ESP8266_ExitUnvarnishSend();
    ESP8266_Cmd("AT+CIPCLOSE", "OK", 0, 50);

    return (weather_flag == 0) ? 0 : 1;
}
