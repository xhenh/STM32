#ifndef __DS1302_H
#define __DS1302_H
#include "bsp_SysTick.h"

/* GPIO 宏 — PB7=RST, PB8=DATA, PB9=SCK */
#define DS1302_IO_IN()   {GPIOB->CRH &= 0xFFFFFFF0; GPIOB->CRH |= 8<<0;}
#define DS1302_IO_OUT()  {GPIOB->CRH &= 0xFFFFFFF0; GPIOB->CRH |= 3<<0;}
#define DS1302_DATA_OUT  PBout(8)
#define DS1302_DATA_IN   PBin(8)
#define DS1302_SCK       PBout(9)
#define DS1302_RST       PBout(7)

/* 寄存器地址 */
#define ds1302_sec_add        0x80
#define ds1302_min_add        0x82
#define ds1302_hr_add         0x84
#define ds1302_date_add       0x86
#define ds1302_month_add      0x88
#define ds1302_day_add        0x8a
#define ds1302_year_add       0x8c
#define ds1302_control_add    0x8e

/* buf[] 索引 */
#define BUF_SEC   0
#define BUF_MIN   1
#define BUF_HR    2
#define BUF_DATE  3
#define BUF_MON   4
#define BUF_DAY   5
#define BUF_YR    6
#define BUF_CTRL  7

/* ---- 核心接口 ---- */
void DS1302_Init(void);

/* 单字节读写（PRIMASK 保护） */
void DS1302_Write_Byte(u8 addr, u8 data);
u8   DS1302_Read_Byte(u8 addr);

/* setTime：NTP 解析后的 BCD 时间，定义在 ds1302.c */
/* 索引 0~6 = yr/mon/date/hr/min/sec/day */
extern u8 setTime[7];

/* ---- Burst 模式读写（一次 RST 脉冲，推荐使用） ---- */

/* Burst 读全部 8 个寄存器到 buf[0..7]。返回 1=数据合法，0=数据无效。 */
u8   DS1302_Read_Burst(u8 *buf);

/* Burst 写全部 8 个寄存器。buf[BUF_CTRL] 在写入中确定 WP 状态。 */
void DS1302_Write_Burst(const u8 *buf);

/* ---- 兼容旧接口（内部改用 Burst，行为不变） ---- */

/* 读全部 8 个寄存器（内部 Burst 读，单次，不重试）。返回 1=成功。 */
u8   DS1302_Read_All(u8 *buf);

/* 写全部 8 个寄存器（内部 Burst 写 + 一次读回验证）。返回 1=成功。 */
u8   DS1302_Write_All(const u8 *buf);

#endif
