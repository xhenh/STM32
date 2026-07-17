#ifndef __DS1302_H
#define __DS1302_H
#include "bsp_SysTick.h"
/* bsp_SysTick.h provides: PBout(), PBin(), uint32_t, etc. */

/* PB7=RST(CE), PB8=DATA, PB9=SCLK — 引脚宏在 .c 文件内定义 */

/* 寄存器地址（读命令 = 地址 | 0x01） */
#define DS1302_SEC_ADD   0x80
#define DS1302_MIN_ADD   0x82
#define DS1302_HR_ADD    0x84
#define DS1302_DATE_ADD  0x86
#define DS1302_MON_ADD   0x88
#define DS1302_DAY_ADD   0x8A
#define DS1302_YR_ADD    0x8C
#define DS1302_CTRL_ADD  0x8E

/* buf[] 索引（DS1302_Read_All / DS1302_Write_All 用） */
#define BUF_SEC   0
#define BUF_MIN   1
#define BUF_HR    2
#define BUF_DATE  3
#define BUF_MON   4
#define BUF_DAY   5
#define BUF_YR    6
#define BUF_CTRL  7

/* setTime：NTP 解析后的 BCD 时间，索引 0~6 = yr/mon/date/hr/min/sec/day */
extern uint8_t setTime[7];

/* ---- 核心接口 ---- */
void    DS1302_Init(void);                       /* 初始化 GPIO */
void    DS1302_Write_Byte(uint8_t addr, uint8_t data);  /* 单字节写 */
uint8_t DS1302_Read_Byte(uint8_t addr);          /* 单字节读 */
uint8_t DS1302_Read_All(uint8_t *buf);           /* 读全部时间寄存器 */
uint8_t DS1302_Write_All(const uint8_t *buf);    /* 写全部时间寄存器 */

#endif
