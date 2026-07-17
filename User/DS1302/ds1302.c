#include "ds1302.h"

/* setTime：NTP 解析后的 BCD 时间，索引 0~6 = yr/mon/date/hr/min/sec/day */
uint8_t setTime[7] = {0,0,0,0,0,0,0};

/* ===== 引脚操作（CE=PB7, DATA=PB8, SCLK=PB9） ===== */
#define CE_L()    GPIO_ResetBits(GPIOB, GPIO_Pin_7)
#define CE_H()    GPIO_SetBits(GPIOB, GPIO_Pin_7)
#define DATA_L()  GPIO_ResetBits(GPIOB, GPIO_Pin_8)
#define DATA_H()  GPIO_SetBits(GPIOB, GPIO_Pin_8)
#define SCLK_L()  GPIO_ResetBits(GPIOB, GPIO_Pin_9)
#define SCLK_H()  GPIO_SetBits(GPIOB, GPIO_Pin_9)

/* ===== DATA 线方向切换 ===== */
static void DATA_OUT(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_8;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_PP;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(GPIOB, &GPIO_InitStructure);
}

static void DATA_IN(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_8;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IN_FLOATING;
    GPIO_Init(GPIOB, &GPIO_InitStructure);
}

/* ===== 简易延时 ===== */
static void delay_short(void)
{
    volatile uint32_t i;
    for (i = 0; i < 200; i++);
}

/* ===== 初始化 ===== */
void DS1302_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOB, ENABLE);

    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_7 | GPIO_Pin_8 | GPIO_Pin_9;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_PP;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(GPIOB, &GPIO_InitStructure);

    CE_L();
    SCLK_L();
}

/* ===== 向 DATA 线写一个字节 ===== */
static void DS1302_Write_OneByte(uint8_t data)
{
    uint8_t i;
    for (i = 0; i < 8; i++) {
        SCLK_L();
        if (data & 0x01) DATA_H(); else DATA_L();
        delay_short();
        SCLK_H();
        delay_short();
        data >>= 1;
    }
}

/* ===== 写寄存器 ===== */
static void DS1302_Write_Rig(uint8_t addr, uint8_t data)
{
    CE_L(); SCLK_L();   delay_short();
    CE_H();             delay_short();
    DS1302_Write_OneByte(addr);     /* 地址（bit0=0 表示写） */
    DS1302_Write_OneByte(data);
    CE_L();
}

/* ===== 读寄存器 ===== */
static uint8_t DS1302_Read_Rig(uint8_t addr)
{
    uint8_t i, return_data = 0;

    CE_L(); SCLK_L();   delay_short();
    CE_H();             delay_short();

    DS1302_Write_OneByte(addr);     /* 地址（bit0=1 表示读） */

    DATA_IN();                      /* DATA 切为输入 */
    delay_short();

    for (i = 0; i < 8; i++) {
        delay_short();
        return_data >>= 1;
        SCLK_H();       delay_short();
        SCLK_L();       delay_short();
        if (GPIO_ReadInputDataBit(GPIOB, GPIO_Pin_8))
            return_data |= 0x80;
    }

    CE_L();
    DATA_L();
    DATA_OUT();                     /* DATA 切回输出 */
    return return_data;
}

/* ===== 公开接口（带 PRIMASK 保护） ===== */

void DS1302_Write_Byte(uint8_t addr, uint8_t data)
{
    uint32_t primask = __get_PRIMASK();
    __disable_irq();
    DS1302_Write_Rig(addr, data);
    __set_PRIMASK(primask);
}

uint8_t DS1302_Read_Byte(uint8_t addr)
{
    uint8_t temp;
    uint32_t primask = __get_PRIMASK();
    __disable_irq();
    temp = DS1302_Read_Rig(addr | 0x01);  /* 补上读标志 */
    __set_PRIMASK(primask);
    return temp;
}

/* ===== 读全部时间寄存器 ===== */
uint8_t DS1302_Read_All(uint8_t *buf)
{
    uint32_t primask = __get_PRIMASK();
    __disable_irq();

    buf[BUF_SEC]  = DS1302_Read_Rig(0x81) & 0x7F;  /* 掩掉 CH 位 */
    buf[BUF_MIN]  = DS1302_Read_Rig(0x83);
    buf[BUF_HR]   = DS1302_Read_Rig(0x85);
    buf[BUF_DATE] = DS1302_Read_Rig(0x87);
    buf[BUF_MON]  = DS1302_Read_Rig(0x89);
    buf[BUF_DAY]  = DS1302_Read_Rig(0x8B);
    buf[BUF_YR]   = DS1302_Read_Rig(0x8D);

    __set_PRIMASK(primask);
    return 1;
}

/* ===== 写全部时间寄存器 ===== */
uint8_t DS1302_Write_All(const uint8_t *buf)
{
    uint32_t primask = __get_PRIMASK();
    __disable_irq();

    DS1302_Write_Rig(0x8E, 0x00);          /* 关写保护 */
    DS1302_Write_Rig(0x80, buf[BUF_SEC]);
    DS1302_Write_Rig(0x82, buf[BUF_MIN]);
    DS1302_Write_Rig(0x84, buf[BUF_HR]);
    DS1302_Write_Rig(0x86, buf[BUF_DATE]);
    DS1302_Write_Rig(0x88, buf[BUF_MON]);
    DS1302_Write_Rig(0x8A, buf[BUF_DAY]);
    DS1302_Write_Rig(0x8C, buf[BUF_YR]);
    DS1302_Write_Rig(0x8E, 0x80);          /* 开写保护 */

    __set_PRIMASK(primask);
    return 1;
}
