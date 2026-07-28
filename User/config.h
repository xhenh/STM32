#ifndef __CONFIG_H
#define __CONFIG_H

/********************************** WiFi 配置 **********************************/
#define WIFI_SSID                       "CMCC-69af"
#define WIFI_PASSWORD                   "v7Xmc5Vs"

/********************************** 时间 API 配置 **********************************/
#define TIME_API_HOST                   "api.nowapi.com"
#define TIME_API_PORT                   "80"
#define TIME_API_PATH                   "http://api.nowapi.com/?app=life.time&appkey=66949&sign=be1afb945065491a16ca30e41cee2a2f&format=json"

/********************************** 天气 API 配置 **********************************/
#define WEATHER_API_HOST                "api.seniverse.com"
#define WEATHER_API_PORT                "80"
#define WEATHER_API_PATH                "https://api.seniverse.com/v3/weather/now.json?key=S1k56QqjcwA6xIx9A&location=guangzhou&language=zh-Hans&unit=c"

/********************************** 阈值默认值 **********************************/
#define DEFAULT_TEMP_HIGH               35
#define DEFAULT_TEMP_LOW                15
#define DEFAULT_HUMI_HIGH               90
#define DEFAULT_HUMI_LOW                30

/********************************** 时间补偿 **********************************/
#define NTP_FIXED_OFFSET_SEC            0       /* DS1302 written immediately after parse, no fixed offset needed */

/********************************** 网络重试参数 **********************************/
#define WIFI_JOIN_TIMEOUT_MS            5000
#define TCP_LINK_RETRY_MAX              5
#define UNVARNISH_RETRY_MAX             5
#define HTTP_RETRY_MAX                  15
#define WIFI_RETRY_INTERVAL_TICK        500     /* 10ms 单位，即 5 秒 */

#endif
