#ifndef __APP_H
#define __APP_H

#include "stm32f10x.h"
#include "config.h"

/********************************** 按键引脚 (5 keys, all on GPIOA) **********************************/
/*
 *  PA4  KEY_REFRESH   IPD  (active high) — 刷新键
 *  PA5  KEY_SET       IPU  (active low)  — 切换设置选择键
 *  PA6  KEY_UP        IPU  (active low)  — ⬆️
 *  PA7  KEY_DOWN      IPU  (active low)  — ⬇️
 *  PA8  KEY_PAGE      IPU  (active low)  — 切换页面键
 *  All _RD macros return 1 = pressed, 0 = not pressed.
 */
#define KEY_REFRESH_RD   ((GPIOA->IDR & GPIO_Pin_4) ? 1 : 0)
#define KEY_SET_RD       (!PAin(5))
#define KEY_UP_RD        (!PAin(6))
#define KEY_DOWN_RD      (!PAin(7))
#define KEY_PAGE_RD      (!PAin(8))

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
    NET_OFFLINE       = 0,    /* not initialized */
    NET_WIFI_PENDING  = 1,    /* WiFi connect pending (background task) */
    NET_WIFI_FAIL     = 2,    /* WiFi connect failed */
    NET_WIFI_OK       = 3,    /* WiFi connected, waiting for time sync */
    NET_TIME_OK       = 4,    /* time synced, waiting for weather */
    NET_READY         = 5,    /* all ready */
} NetState_t;

/********************************** Stop Mode **********************************/
extern volatile uint32_t g_stop_timeout_tick;   /* stop timeout in 10ms units, set via serial */
extern volatile uint8_t  g_stop_woke_up;         /* set after stop wakeup, cleared on first REFRESH */

/********************************** EXTI 按键请求标志 (ISR 维护, 主循环读取) **********************************/
extern volatile uint8_t g_key_page_req;       /* ISR toggles 0↔1 each press; 0=PAGE_MAIN, 1=PAGE_SETTINGS */
extern volatile uint8_t g_key_refresh_req;    /* KEY_REFRESH pressed → ISR sets to 1, main loop clears */
extern volatile uint32_t g_last_activity_tick; /* updated by key ISRs, used for stop-mode idle timeout */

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

/********************************** DS1302 RTC 接口 (hardware clock — absolute authority) **********************************/
/*
 *  时间数据流：
 *
 *    DS1302 硬件（纽扣电池保持走时）
 *       │  SPI 读取（每 200ms）
 *       ▼
 *    RTC_Update() → g_rtc_year/mon/day/hour/min/sec/week
 *       │  （全局变量，唯一时间真相）
 *       ├──→ OLED 显示（年月日时分秒星期）
 *       │
 *       └── 写入路径（唯一写入源）：
 *            NTP API 响应 → 解析 → 补偿 → DS1302_Write_Time_8266() → DS1302
 *            写入成功后 g_rtc_valid = 1
 *
 *   g_rtc_valid 标志：
 *     0 = DS1302 从未被 NTP 写入过有效时间（寄存器全是出厂/随机值）
 *     1 = 已成功同步过一次 NTP 时间
 */
extern uint16_t g_rtc_year;
extern uint8_t  g_rtc_mon, g_rtc_day, g_rtc_hour, g_rtc_min, g_rtc_sec, g_rtc_week;
extern uint8_t  g_rtc_valid;  /* 1 = DS1302 has been synced by NTP at least once */

void RTC_Update(void);   /* read DS1302 → g_rtc_*, call every 200ms */

/********************************** 应用层接口 **********************************/
void App_Init(void);
void App_Run(void);

#endif
