#ifndef __APP_H
#define __APP_H

#include "stm32f10x.h"
#include "config.h"

/********************************** 系统状态枚举 **********************************/
typedef enum {
    PAGE_MAIN       = 0,    /* 桌面主界面 */
    PAGE_SETTINGS   = 1,    /* 阈值设置界面 */
} Page_t;

typedef enum {
    SET_NORMAL      = 0,    /* 正常采集模式 */
    SET_TEMP_H      = 1,    /* 设置温度上限 */
    SET_TEMP_L      = 2,    /* 设置温度下限 */
    SET_HUMI_H      = 3,    /* 设置湿度上限 */
    SET_HUMI_L      = 4,    /* 设置湿度下限 */
} SettingsMode_t;

typedef enum {
    NET_OFFLINE     = 0,    /* 未初始化 */
    NET_WIFI_FAIL   = 1,    /* WiFi 连接失败 */
    NET_WIFI_OK     = 2,    /* WiFi 已连，待获取时间 */
    NET_TIME_OK     = 3,    /* 时间已获取，待获取天气 */
    NET_READY       = 4,    /* 全部就绪 */
} NetState_t;

/********************************** 全局状态变量 **********************************/
extern Page_t           g_page;
extern SettingsMode_t   g_set_mode;
extern NetState_t       g_net_state;
extern uint8_t          g_weather_code;
extern int8_t            g_weather_temp;
extern uint8_t          g_temp_high, g_temp_low;
extern uint8_t          g_humi_high, g_humi_low;
extern uint8_t          g_temperature, g_humidity;

/********************************** 时间补偿 **********************************/
extern uint32_t g_ntp_parse_tick;   /* time_i captured when NTP response parsed */

/********************************** SoftRTC 接口 **********************************/
extern uint16_t g_rtc_year;
extern uint8_t  g_rtc_mon, g_rtc_day, g_rtc_hour, g_rtc_min, g_rtc_sec, g_rtc_week;

void SoftRTC_Sync(uint16_t year, uint8_t mon, uint8_t day,
                  uint8_t hour, uint8_t min, uint8_t sec, uint8_t week);
void SoftRTC_Tick(void);

/********************************** 应用层接口 **********************************/
void App_Init(void);
void App_Run(void);

#endif
