#ifndef __APP_TIME_H
#define __APP_TIME_H

#include "stm32f10x.h"

uint8_t Time_NetSync(void);              /* return 0=success, 1=fail */
void Time_WeekdayDisplay(uint8_t week);  /* display weekday + weather temp on OLED */

uint16_t atoi16(char *str, uint16_t base);
char c2d(uint8_t c);

#endif
