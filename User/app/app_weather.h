#ifndef __APP_WEATHER_H
#define __APP_WEATHER_H

#include "stm32f10x.h"

extern int8_t g_weather_temp;   /* weather temperature from API */

uint8_t Weather_Fetch(void);    /* return 0=success, 1=fail */
void Weather_Display(uint8_t code);

#endif
