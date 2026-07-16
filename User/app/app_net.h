#ifndef __APP_NET_H
#define __APP_NET_H

#include "stm32f10x.h"
#include "config.h"

/********************************** Network Task Type **********************************/
typedef enum {
    NET_TASK_NONE      = 0,
    NET_TASK_WIFI_JOIN = 1,
    NET_TASK_TIME_SYNC = 2,
    NET_TASK_WEATHER   = 3,
} NetTask_t;

/********************************** Network Step State **********************************/
typedef enum {
    NET_STEP_IDLE,
    /* WiFi join */
    NET_STEP_WIFI_SEND,          /* sent AT+CWJAP, waiting for OK */
    /* TCP / HTTP common */
    NET_STEP_TCP_CONNECT,        /* sent AT+CIPSTART */
    NET_STEP_TCP_WAIT,           /* waiting for CONNECT / ALREADY CONNECT */
    NET_STEP_UNVARNISH_1,        /* sent AT+CIPMODE=1 */
    NET_STEP_UNVARNISH_1_WAIT,   /* waiting for OK */
    NET_STEP_UNVARNISH_2,        /* sent AT+CIPSEND */
    NET_STEP_UNVARNISH_2_WAIT,   /* waiting for ">" */
    NET_STEP_HTTP_SEND,          /* sent HTTP GET */
    NET_STEP_HTTP_WAIT,          /* waiting for response keyword */
    NET_STEP_PARSE,              /* parse JSON */
    NET_STEP_CLOSE,              /* sent AT+CIPCLOSE (non-transparent) */
    NET_STEP_EXIT_TX,            /* sent "+++" (exit transparent */
    NET_STEP_CLOSE_TX,           /* sent AT+CIPCLOSE after exit transparent */
    NET_STEP_DONE,
    NET_STEP_ERROR,
} NetStep_t;

/********************************** Global Interface **********************************/
extern volatile uint8_t g_net_manual_trigger;   /* set by KEY_REFRESH (PA4) to trigger manual refresh */

void NetTask_Init(void);
void NetTask_Run(void);

#endif
