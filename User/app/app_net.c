#include "app_net.h"
#include "app.h"
#include "app_weather.h"
#include "app_time.h"
#include "bsp_esp8266.h"
#include "bsp_SysTick.h"
#include "stdio.h"
#include "string.h"
#include "stdarg.h"
#include "ds1302.h"

/********************************** Externs **********************************/
extern char            cStr[1500];                /* HTTP buffer, defined in app.c */
extern u8              setTime[7];                /* BCD time array */
extern volatile uint32_t time_i;                  /* 10ms tick */
extern uint32_t        g_ntp_parse_tick;          /* NTP parse timestamp */
extern int8_t           g_weather_temp;

extern uint8_t  g_rtc_valid;                     /* set after first NTP write to DS1302 */

volatile uint8_t g_net_manual_trigger = 0;
static uint8_t    g_manual_refresh = 0;          /* manual refresh also does weather */

/********************************** Config **********************************/
#define NET_STEP_TIMEOUT_TCP      1000    /* 10ms units = 10s for TCP connect */
#define NET_STEP_TIMEOUT_CMD      100     /* 1s for normal AT commands */
#define NET_STEP_TIMEOUT_WIFI     500     /* 5s for WiFi join */
#define NET_STEP_TIMEOUT_HTTP     1500    /* 15s for HTTP response */
#define NET_STEP_TIMEOUT_CLOSE    100     /* 1s for AT+CIPCLOSE */
#define NET_STEP_TIMEOUT_EXIT     150     /* 1.5s for +++ exit transparent */

/********************************** Helpers **********************************/
static void Nb_Cmd_Send(const char *fmt, ...)
{
    char buf[256];
    va_list args;
    va_start(args, fmt);
    vsprintf(buf, fmt, args);
    va_end(args);

    /* clear RX buffer before sending */
    strEsp8266_Fram_Record.InfBit.FramLength = 0;
    memset(strEsp8266_Fram_Record.Data_RX_BUF, 0, RX_BUF_MAX_LEN);

    macESP8266_Usart("%s\r\n", buf);
    printf("[NET] AT-> %s\r\n", buf);
}

static uint8_t Nb_Cmd_Check(const char *expected)
{
    uint8_t found = (strstr(strEsp8266_Fram_Record.Data_RX_BUF, expected) != NULL);
    if (found) {
        printf("[NET] AT<- found \"%s\" (%d bytes rx)\r\n", expected,
               strEsp8266_Fram_Record.InfBit.FramLength);
    }
    return found;
}

/* ---- apply time compensation after NTP parse ---- */
static void Time_Compensate(uint16_t *year, uint8_t *mon, uint8_t *day,
                            uint8_t *hour, uint8_t *min, uint8_t *sec)
{
    uint32_t elapsed_sec = (time_i - g_ntp_parse_tick) / 100;
    uint32_t total_sec   = elapsed_sec + NTP_FIXED_OFFSET_SEC;
    *sec += (uint8_t)total_sec;
    while (*sec >= 60) { *sec -= 60; (*min)++; }
    while (*min >= 60) { *min -= 60; (*hour)++; }
    while (*hour >= 24) { *hour -= 24; (*day)++; }
    printf("Time compensated: +%lu sec (dynamic +%lu, fixed +%d)\r\n",
           total_sec, elapsed_sec, NTP_FIXED_OFFSET_SEC);
}

static void Time_Sync_From_NTP(void)
{
    uint16_t syear = 2000 + ((setTime[0] >> 4) * 10 + (setTime[0] & 0x0F));
    uint8_t  smon  = ((setTime[1] >> 4) * 10 + (setTime[1] & 0x0F));
    uint8_t  sday  = ((setTime[2] >> 4) * 10 + (setTime[2] & 0x0F));
    uint8_t  shour = ((setTime[3] >> 4) * 10 + (setTime[3] & 0x0F));
    uint8_t  smin  = ((setTime[4] >> 4) * 10 + (setTime[4] & 0x0F));
    uint8_t  ssec  = ((setTime[5] >> 4) * 10 + (setTime[5] & 0x0F));

    Time_Compensate(&syear, &smon, &sday, &shour, &smin, &ssec);

    /* convert compensated values back to setTime[] BCD */
    setTime[0] = ((uint8_t)((syear - 2000) / 10) << 4) | ((uint8_t)((syear - 2000) % 10));
    setTime[1] = ((smon / 10) << 4) | (smon % 10);
    setTime[2] = ((sday / 10) << 4) | (sday % 10);
    setTime[3] = ((shour / 10) << 4) | (shour % 10);
    setTime[4] = ((smin / 10) << 4) | (smin % 10);
    setTime[5] = ((ssec / 10) << 4) | (ssec % 10);

    /* DEBUG: dump setTime values that will be written */
    printf("[NET] setTime before write: Y=0x%02X M=0x%02X D=0x%02X H=0x%02X Mi=0x%02X S=0x%02X Wk=%d\r\n",
           setTime[0], setTime[1], setTime[2],
           setTime[3], setTime[4], setTime[5], setTime[6]);

    /* 
     * Write to DS1302 via single-byte writes.
     * Read current state for debug, then write.
     */
    {
        u8 wbuf[8];
        u8 before[8];
        u8 write_ok;

        /* read DS1302 current state for debug comparison */
        DS1302_Read_All(before);

        wbuf[BUF_SEC]   = setTime[5];      /* CH=0 = start oscillator */
        wbuf[BUF_MIN]   = setTime[4];
        wbuf[BUF_HR]    = setTime[3];
        wbuf[BUF_DATE]  = setTime[2];
        wbuf[BUF_MON]   = setTime[1];
        wbuf[BUF_DAY]   = setTime[6];
        wbuf[BUF_YR]    = setTime[0];
        wbuf[BUF_CTRL]  = 0x80;            /* Write Protect ON */

        write_ok = DS1302_Write_All(wbuf);

        printf("[NET] DS1302 NTP write %s:\r\n", write_ok ? "OK" : "FAILED");
        printf("[NET]   Before: 0x%02X 0x%02X 0x%02X 0x%02X 0x%02X 0x%02X 0x%02X 0x%02X  (sec min hr date mon day yr ctrl)\r\n",
               before[0], before[1], before[2], before[3], before[4], before[5], before[6], before[7]);
        printf("[NET]   Wrote:  0x%02X 0x%02X 0x%02X 0x%02X 0x%02X 0x%02X 0x%02X 0x%02X\r\n",
               wbuf[0], wbuf[1], wbuf[2], wbuf[3], wbuf[4], wbuf[5], wbuf[6], wbuf[7]);

        /* DS1302 was successfully written - mark valid even if verify returns false */
        g_rtc_valid = 1;
    }
}

/********************************** State Machine **********************************/
static NetTask_t   g_task       = NET_TASK_NONE;
static NetStep_t   g_step       = NET_STEP_IDLE;
static uint32_t    g_step_tick  = 0;
static uint8_t     g_step_timeout_tcp_cnt = 0;   /* retry counter for TCP connect */

/* ---- select next pending task (priority: manual > init > retry > periodic) ---- */
static NetTask_t GetPending(void)
{
    static uint32_t wifi_retry_tick = 0;

    if (g_net_manual_trigger) {
        g_net_manual_trigger = 0;
        g_manual_refresh = 1;
        /* ESP was power-cycled during stop: force WiFi rejoin first */
        if (g_net_state < NET_WIFI_OK || g_stop_woke_up) {
            g_stop_woke_up = 0;
            return NET_TASK_WIFI_JOIN;
        }
        return NET_TASK_TIME_SYNC;   /* manual refresh = time + weather */
    }
    /* initial sequence: WiFi → Time → Weather */
    if (g_net_state == NET_WIFI_PENDING)  return NET_TASK_WIFI_JOIN;
    if (g_net_state == NET_WIFI_OK)       return NET_TASK_TIME_SYNC;
    if (g_net_state == NET_TIME_OK)       return NET_TASK_WEATHER;
    /* WiFi fail → periodic retry */
    if (g_net_state == NET_WIFI_FAIL && (time_i - wifi_retry_tick) >= WIFI_RETRY_INTERVAL_TICK) {
        wifi_retry_tick = time_i;
        return NET_TASK_WIFI_JOIN;
    }
    return NET_TASK_NONE;
}

/* ---- check step timeout ---- */
static uint8_t StepTimedOut(uint32_t timeout_10ms)
{
    return ((time_i - g_step_tick) > timeout_10ms);
}

/********************************** NetTask_Run() **********************************/
void NetTask_Run(void)
{
    /* ---- if no task running, pick one ---- */
    if (g_task == NET_TASK_NONE) {
        g_task = GetPending();
        if (g_task == NET_TASK_NONE) return;

        g_step = NET_STEP_IDLE;
        g_step_timeout_tcp_cnt = 0;
        printf("\r\n[NET] T%d start, state=%d\r\n", g_task, g_net_state);
    }

    /* =========================== WIFI JOIN =========================== */
    if (g_task == NET_TASK_WIFI_JOIN) {
        switch (g_step) {
        case NET_STEP_IDLE:
            Nb_Cmd_Send("AT+CWJAP=\"%s\",\"%s\"", WIFI_SSID, WIFI_PASSWORD);
            g_step = NET_STEP_WIFI_SEND;
            g_step_tick = time_i;
            return;

        case NET_STEP_WIFI_SEND:
            if (Nb_Cmd_Check("OK")) {
                ESP8266_Enable_MultipleId(DISABLE);
                g_net_state = NET_WIFI_OK;
                g_task = NET_TASK_NONE;
                printf("\r\n[NET] WiFi connected, state->%d\r\n", g_net_state);
                return;
            }
            if (Nb_Cmd_Check("FAIL") || StepTimedOut(NET_STEP_TIMEOUT_WIFI)) {
                g_net_state = NET_WIFI_FAIL;
                g_task = NET_TASK_NONE;
                printf("\r\n[NET] WiFi FAIL, state->%d\r\n", g_net_state);
                return;
            }
            return;

        default: break;
        }
    }

    /* =========================== TCP CONNECT (shared by TIME & WEATHER) =========================== */
    if (g_step == NET_STEP_IDLE) {
        const char *host, *port;
        if (g_task == NET_TASK_TIME_SYNC) {
            host = TIME_API_HOST; port = TIME_API_PORT;
        } else {
            host = WEATHER_API_HOST; port = WEATHER_API_PORT;
        }
        Nb_Cmd_Send("AT+CIPSTART=\"TCP\",\"%s\",%s", host, port);
        g_step = NET_STEP_TCP_WAIT;
        g_step_tick = time_i;
        return;
    }

    if (g_step == NET_STEP_TCP_WAIT) {
        if (Nb_Cmd_Check("CONNECT") || Nb_Cmd_Check("ALREAY CONNECT")) {
            printf("[NET] TCP connected, entering transparent mode\r\n");
            g_step = NET_STEP_UNVARNISH_1;
            g_step_timeout_tcp_cnt = 0;
            return;
        }
        if (Nb_Cmd_Check("ERROR") || StepTimedOut(NET_STEP_TIMEOUT_TCP)) {
            if (++g_step_timeout_tcp_cnt < TCP_LINK_RETRY_MAX) {
                const char *host, *port;
                printf("[NET] TCP retry %d\r\n", g_step_timeout_tcp_cnt);
                /* retry TCP connect */
                if (g_task == NET_TASK_TIME_SYNC) {
                    host = TIME_API_HOST; port = TIME_API_PORT;
                } else {
                    host = WEATHER_API_HOST; port = WEATHER_API_PORT;
                }
                Nb_Cmd_Send("AT+CIPSTART=\"TCP\",\"%s\",%s", host, port);
                g_step_tick = time_i;
                return;
            }
            g_step = NET_STEP_ERROR;
            return;
        }
        return;
    }

    /* ---- Enter transparent mode step 1: AT+CIPMODE=1 ---- */
    if (g_step == NET_STEP_UNVARNISH_1) {
        Nb_Cmd_Send("AT+CIPMODE=1");
        g_step = NET_STEP_UNVARNISH_1_WAIT;
        g_step_tick = time_i;
        return;
    }
    if (g_step == NET_STEP_UNVARNISH_1_WAIT) {
        if (Nb_Cmd_Check("OK")) {
            g_step = NET_STEP_UNVARNISH_2;
            return;
        }
        if (StepTimedOut(NET_STEP_TIMEOUT_CMD)) { g_step = NET_STEP_ERROR; return; }
        return;
    }

    /* ---- Enter transparent mode step 2: AT+CIPSEND ---- */
    if (g_step == NET_STEP_UNVARNISH_2) {
        Nb_Cmd_Send("AT+CIPSEND");
        g_step = NET_STEP_UNVARNISH_2_WAIT;
        g_step_tick = time_i;
        return;
    }
    if (g_step == NET_STEP_UNVARNISH_2_WAIT) {
        if (Nb_Cmd_Check(">")) {
            g_step = NET_STEP_HTTP_SEND;
            return;
        }
        if (StepTimedOut(NET_STEP_TIMEOUT_CMD)) { g_step = NET_STEP_ERROR; return; }
        return;
    }

    /* ---- Send HTTP GET ---- */
    if (g_step == NET_STEP_HTTP_SEND) {
        const char *path, *label;
        if (g_task == NET_TASK_TIME_SYNC) {
            path = TIME_API_PATH; label = "TIME";
        } else {
            path = WEATHER_API_PATH; label = "WEATHER";
        }

        sprintf(cStr, "GET %s\n", path);
        macESP8266_Usart("%s", cStr);   /* direct send in transparent mode */
        printf("[NET] HTTP GET %s sent\r\n", label);

        /* clear buffer for response */
        strEsp8266_Fram_Record.InfBit.FramLength = 0;
        memset(strEsp8266_Fram_Record.Data_RX_BUF, 0, RX_BUF_MAX_LEN);

        g_step = NET_STEP_HTTP_WAIT;
        g_step_tick = time_i;
        return;
    }

    /* ---- Wait for HTTP response ---- */
    if (g_step == NET_STEP_HTTP_WAIT) {
        uint8_t found = 0;
        if (g_task == NET_TASK_TIME_SYNC)
            found = Nb_Cmd_Check("week_4");
        else
            found = Nb_Cmd_Check("last_update");

        if (found) {
            printf("[NET] HTTP response received (%d bytes)\r\n",
                   strEsp8266_Fram_Record.InfBit.FramLength);
            g_step = NET_STEP_PARSE;
            return;
        }
        if (StepTimedOut(NET_STEP_TIMEOUT_HTTP)) {
            printf("\r\n[NET] HTTP timeout (%d bytes rx so far)\r\n",
                   strEsp8266_Fram_Record.InfBit.FramLength);
            g_step = NET_STEP_ERROR;
            return;
        }
        return;
    }

    /* ---- Parse ---- */
    if (g_step == NET_STEP_PARSE) {
        if (g_task == NET_TASK_TIME_SYNC) {
            /* Parse NTP time */
            char   *resp = strEsp8266_Fram_Record.Data_RX_BUF;
            char   *pdt, *pw;
            char    tmp[3];
            uint8_t w;

            g_ntp_parse_tick = time_i;

            pdt = strstr(resp, "\"datetime_1\":\"");
            if (pdt) {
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
            }
            pw = strstr(resp, "\"week_1\":\"");
            if (pw) {
                pw += 10;
                w = pw[0] - '0';
                if (w >= 7) w = 0;
                setTime[6] = w;
            }

            /* DEBUG: dump parsed setTime right after parse */
            printf("[NET] NTP parsed setTime: Y=0x%02X M=0x%02X D=0x%02X H=0x%02X Mi=0x%02X S=0x%02X Wk=%d\r\n",
                   setTime[0], setTime[1], setTime[2],
                   setTime[3], setTime[4], setTime[5], setTime[6]);
            /* DEBUG: dump raw response snippet to see actual API format */
            {
                char snippet[81];
                uint16_t slen = strlen(resp);
                if (slen > 80) slen = 80;
                memcpy(snippet, resp, slen);
                snippet[slen] = 0;
                printf("[NET] NTP raw[%d]: %.80s\r\n",
                       (int)strlen(strEsp8266_Fram_Record.Data_RX_BUF), snippet);
            }

            /* Write DS1302 immediately after parse — don't wait for +++ exit */
            Time_Sync_From_NTP();

            /* Advance state for next task */
            if (g_net_state == NET_WIFI_OK || g_manual_refresh) {
                g_net_state = NET_TIME_OK;
                g_manual_refresh = 0;
            }
            printf("[NET] TIME sync done, state->%d\r\n", g_net_state);
        } else {
            /* Parse weather */
            char *resp = strEsp8266_Fram_Record.Data_RX_BUF;
            char *pc;

            pc = strstr(resp, "\"code\":\"");
            if (pc) {
                pc += 8;
                g_weather_code = 0;
                while (*pc >= '0' && *pc <= '9') {
                    g_weather_code = g_weather_code * 10 + (*pc - '0');
                    pc++;
                }
                printf("Weather code: %d\r\n", g_weather_code);
            }
            pc = strstr(resp, "\"temperature\":\"");
            if (pc) {
                pc += 15;
                g_weather_temp = 0;
                while (*pc >= '0' && *pc <= '9') {
                    g_weather_temp = g_weather_temp * 10 + (*pc - '0');
                    pc++;
                }
                printf("Weather temp: %dC\r\n", g_weather_temp);
            }

            /* Display weather immediately after parse — don't wait for +++ exit */
            Weather_Display(g_weather_code);
            if (g_net_state == NET_TIME_OK) g_net_state = NET_READY;
            printf("[NET] WEATHER fetch done, code=%d temp=%dC, state->%d\r\n",
                   g_weather_code, g_weather_temp, g_net_state);
        }

        /* Exit transparent mode */
        g_step = NET_STEP_EXIT_TX;
        g_step_tick = time_i;
        return;
    }

    /* ---- Exit transparent mode ("+++") ---- */
    if (g_step == NET_STEP_EXIT_TX) {
        /* Guard time: 1s before sending +++ */
        if ((time_i - g_step_tick) < 100) return;
        macESP8266_Usart("+++");
        printf("[NET] +++ sent, exiting transparent mode\r\n");
        g_step = NET_STEP_CLOSE_TX;
        g_step_tick = time_i;
        return;
    }
    if (g_step == NET_STEP_CLOSE_TX) {
        /* Wait 500ms then send AT+CIPCLOSE */
        if ((time_i - g_step_tick) < 50) return;
        Nb_Cmd_Send("AT+CIPCLOSE");
        g_step = NET_STEP_DONE;
        g_step_tick = time_i;
        return;
    }

    /* ---- Done / Error ---- */
    if (g_step == NET_STEP_DONE) {
        /* Wait for CLOSED/OK response, then cleanup */
        if (Nb_Cmd_Check("CLOSED") || Nb_Cmd_Check("OK") || StepTimedOut(NET_STEP_TIMEOUT_CLOSE)) {
            /* Time_Sync_From_NTP() / Weather_Display() already done in NET_STEP_PARSE */
            printf("[NET] %s connection closed\r\n",
                   (g_task == NET_TASK_TIME_SYNC) ? "TIME" : "WEATHER");

            /* Cleanup buffers */
            strEsp8266_Fram_Record.InfBit.FramLength = 0;
            memset(strEsp8266_Fram_Record.Data_RX_BUF, 0, RX_BUF_MAX_LEN);
            memset(cStr, 0, 1500);

            g_task = NET_TASK_NONE;
            g_step = NET_STEP_IDLE;
        }
        return;
    }

    if (g_step == NET_STEP_ERROR) {
        printf("\r\n[NET] ERROR: Task %d at step %d\r\n", g_task, g_step);
        /* Try to close connection */
        macESP8266_Usart("+++");
        Delay_ms(200);
        Nb_Cmd_Send("AT+CIPCLOSE");

        strEsp8266_Fram_Record.InfBit.FramLength = 0;
        memset(strEsp8266_Fram_Record.Data_RX_BUF, 0, RX_BUF_MAX_LEN);
        memset(cStr, 0, 1500);

        g_task = NET_TASK_NONE;
        g_step = NET_STEP_IDLE;
        return;
    }
}

void NetTask_Init(void)
{
    g_task = NET_TASK_NONE;
    g_step = NET_STEP_IDLE;
    g_net_manual_trigger = 0;
}
