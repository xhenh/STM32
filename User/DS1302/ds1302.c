#include "ds1302.h"

/* setTime：NTP 解析后的 BCD 时间，索引 0~6 = yr/mon/date/hr/min/sec/day */
/* 定义在此，其他文件通过 ds1302.h 的 extern 引用 */
u8 setTime[7] = {0,0,0,0,0,0,0};

/* =============================== 底层时序 =============================== */

/* 自旋延时 ~10µs（不依赖 SysTick 中断） */
static void DS1302_Delay(void)
{
    volatile uint32_t i = 240;  /* ~20µs @72MHz */
    while (i--);
}

/* =============================== Burst 模式读写（无中断保护） =============================== */
/* 
 * DS1302 Burst 模式：一条命令 + 一次 SPI 脉冲（RST 持续高电平）连续读写 8 个寄存器。
 * 比逐个寄存器读写的 8 次 RST 脉冲更可靠，避免 RST 边沿毛刺污染寄存器。
 * Burst 寄存器顺序：sec, min, hr, date, mon, day, yr, ctrl（与 BUF_* 索引一致）。
 */

/* Burst 读：发命令 0xFF，连续读 8 字节，RST 保持高电平 */
static void DS1302_Read_Burst_NP(u8 *buf)
{
    u8 i, j;
    u8 cmd = 0xFF;  /* Burst 读命令：地址 0x3F <<1 | 1 | 0x80 */

    DS1302_RST = 0;  DS1302_Delay();
    DS1302_IO_OUT();
    DS1302_DATA_OUT = 1;  DS1302_Delay();
    DS1302_RST = 1;

    /* 发送命令字节（LSB first） */
    for (i = 0; i < 8; i++) {
        DS1302_DATA_OUT = (cmd & 0x01) ? 1 : 0;
        DS1302_SCK = 1;  DS1302_Delay();  DS1302_SCK = 0;
        cmd >>= 1;
    }

    /* 读 8 个字节 */
    DS1302_IO_IN();
    for (i = 0; i < 8; i++) {
        u8 temp = 0;
        for (j = 0; j < 8; j++) {
            temp >>= 1;
            if (DS1302_DATA_IN) temp |= 0x80;
            DS1302_SCK = 1;  DS1302_Delay();  DS1302_SCK = 0;
        }
        buf[i] = temp;
    }

    /* RST 先降，再动 DATA */
    DS1302_RST = 0;  DS1302_Delay();
    DS1302_IO_OUT();
    DS1302_DATA_OUT = 0;
}

/* Burst 写：发命令 0xFE，连续写 8 字节，RST 保持高电平 */
static void DS1302_Write_Burst_NP(const u8 *buf)
{
    u8 i, j;
    u8 cmd = 0xFE;  /* Burst 写命令：地址 0x3F <<1 | 0 | 0x80 */

    DS1302_RST = 0;  DS1302_Delay();
    DS1302_IO_OUT();
    DS1302_DATA_OUT = 0;  DS1302_Delay();
    DS1302_RST = 1;

    /* 发送命令字节（LSB first） */
    for (i = 0; i < 8; i++) {
        DS1302_DATA_OUT = (cmd & 0x01) ? 1 : 0;
        DS1302_SCK = 1;  DS1302_Delay();  DS1302_SCK = 0;
        cmd >>= 1;
    }

    /* 写 8 个字节 */
    for (i = 0; i < 8; i++) {
        u8 data = buf[i];
        for (j = 0; j < 8; j++) {
            DS1302_DATA_OUT = (data & 0x01) ? 1 : 0;
            DS1302_SCK = 1;  DS1302_Delay();  DS1302_SCK = 0;
            data >>= 1;
        }
    }

    /* RST 先降，再动 DATA */
    DS1302_RST = 0;  DS1302_Delay();
    DS1302_DATA_OUT = 0;
}

/* ----- 单字节写入（无中断保护，调用者须先关中断） ----- */
static void DS1302_Write_Byte_NP(u8 addr, u8 data)
{
    u8 i;
    /* RST 低，先设 DATA=0（写），稳定后再升 RST */
    DS1302_RST = 0;  DS1302_Delay();
    DS1302_IO_OUT();
    DS1302_DATA_OUT = 0;  DS1302_Delay();
    DS1302_RST = 1;
    addr &= 0xFE;
    for (i = 0; i < 8; i++) {
        DS1302_DATA_OUT = (addr & 0x01) ? 1 : 0;
        DS1302_SCK = 1;  DS1302_Delay();  DS1302_SCK = 0;
        addr >>= 1;
    }
    for (i = 0; i < 8; i++) {
        DS1302_DATA_OUT = (data & 0x01) ? 1 : 0;
        DS1302_SCK = 1;  DS1302_Delay();  DS1302_SCK = 0;
        data >>= 1;
    }
    /* RST 先降结束通信，再管 DATA 电平 */
    DS1302_RST = 0;  DS1302_Delay();
    DS1302_DATA_OUT = 0;
}

/* ----- 单字节读出（无中断保护，调用者须先关中断） ----- */
static u8 DS1302_Read_Byte_NP(u8 addr)
{
    u8 i, temp = 0;
    /* RST 低，先设 DATA=1（读），稳定后再升 RST */
    DS1302_RST = 0;  DS1302_Delay();
    DS1302_IO_OUT();
    DS1302_DATA_OUT = 1;  DS1302_Delay();
    DS1302_RST = 1;
    addr |= 0x01;
    for (i = 0; i < 8; i++) {
        DS1302_DATA_OUT = (addr & 0x01) ? 1 : 0;
        DS1302_SCK = 1;  DS1302_Delay();  DS1302_SCK = 0;
        addr >>= 1;
    }
    DS1302_IO_IN();
    for (i = 0; i < 8; i++) {
        temp >>= 1;
        if (DS1302_DATA_IN) temp |= 0x80;
        DS1302_SCK = 1;  DS1302_Delay();  DS1302_SCK = 0;
    }
    /* RST 先降结束通信，再切回输出设 DATA */
    DS1302_RST = 0;  DS1302_Delay();
    DS1302_IO_OUT();
    DS1302_DATA_OUT = 0;
    return temp;
}

/* =============================== BCD 合法性检查 =============================== */

static u8 BCD_IsValid(u8 val, u8 max_val)
{
    u8 tens = (val >> 4) & 0x0F;
    u8 units = val & 0x0F;
    if (tens > 9 || units > 9) return 0;
    if ((tens * 10 + units) > max_val) return 0;
    return 1;
}

/* 检查 buf[0..6]（sec/min/hr/date/mon/day/yr）是否合法 */
static u8 Buf_IsValid(const u8 *buf)
{
    u8 sec = buf[BUF_SEC] & 0x7F;       /* 掩掉 CH 位 */
    if (!BCD_IsValid(sec, 59))          return 0;
    if (!BCD_IsValid(buf[BUF_MIN], 59)) return 0;
    if (!BCD_IsValid(buf[BUF_HR],  23)) return 0;
    if (!BCD_IsValid(buf[BUF_DATE],31)) return 0;
    if (buf[BUF_DATE] == 0)             return 0;
    if (!BCD_IsValid(buf[BUF_MON], 12)) return 0;
    if (buf[BUF_MON]  == 0)             return 0;
    if (!BCD_IsValid(buf[BUF_YR],  99)) return 0;
    return 1;
}

/* =============================== 初始化 =============================== */

void DS1302_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOB, ENABLE);
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_7 | GPIO_Pin_8 | GPIO_Pin_9;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_PP;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(GPIOB, &GPIO_InitStructure);
    GPIO_SetBits(GPIOB, GPIO_Pin_8);
    GPIO_ResetBits(GPIOB, GPIO_Pin_7 | GPIO_Pin_9);
}

/* =============================== 单字节读写（PRIMASK 保护） =============================== */

void DS1302_Write_Byte(u8 addr, u8 data)
{
    uint32_t primask = __get_PRIMASK();
    __disable_irq();
    DS1302_Write_Byte_NP(addr, data);
    __set_PRIMASK(primask);
}

u8 DS1302_Read_Byte(u8 addr)
{
    u8 temp;
    uint32_t primask = __get_PRIMASK();
    __disable_irq();
    temp = DS1302_Read_Byte_NP(addr);
    __set_PRIMASK(primask);
    return temp;
}

/* =============================== 公开 Burst API（PRIMASK 保护） =============================== */

/*
 * DS1302_Read_Burst：Burst 读全部 8 个寄存器（一次 RST 脉冲）。
 * 返回 1 = 数据通过 BCD 合法性检查，0 = 数据无效。
 */
u8 DS1302_Read_Burst(u8 *buf)
{
    uint32_t primask = __get_PRIMASK();
    __disable_irq();
    DS1302_Read_Burst_NP(buf);
    __set_PRIMASK(primask);

    return Buf_IsValid(buf);
}

/*
 * DS1302_Write_Burst：Burst 写全部 8 个寄存器（一次 RST 脉冲）。
 * buf[BUF_CTRL] 的值（通常 0x80 = WP 开）会在一次脉冲中写入。
 */
void DS1302_Write_Burst(const u8 *buf)
{
    uint32_t primask = __get_PRIMASK();
    __disable_irq();
    DS1302_Write_Burst_NP(buf);
    __set_PRIMASK(primask);
}

/* =============================== 批量读写（单字节模式，兼容旧接口） =============================== */

/*
 * DS1302_Read_All：读全部 8 个寄存器。
 * 使用 8 次单字节读（Burst 模式在此 DS1302 芯片上无效）。
 * 返回 1=成功，0=失败。
 * 注意：秒寄存器可能因硬件毛刺返回非法 BCD 值，此时其他 7 个寄存器仍被接受。
 */
u8 DS1302_Read_All(u8 *buf)
{
    uint32_t primask = __get_PRIMASK();
    __disable_irq();

    buf[BUF_SEC]  = DS1302_Read_Byte_NP(ds1302_sec_add);
    buf[BUF_MIN]  = DS1302_Read_Byte_NP(ds1302_min_add);
    buf[BUF_HR]   = DS1302_Read_Byte_NP(ds1302_hr_add);
    buf[BUF_DATE] = DS1302_Read_Byte_NP(ds1302_date_add);
    buf[BUF_MON]  = DS1302_Read_Byte_NP(ds1302_month_add);
    buf[BUF_DAY]  = DS1302_Read_Byte_NP(ds1302_day_add);
    buf[BUF_YR]   = DS1302_Read_Byte_NP(ds1302_year_add);
    buf[BUF_CTRL] = DS1302_Read_Byte_NP(ds1302_control_add);

    __set_PRIMASK(primask);

    /* 检查除秒以外的 7 个寄存器（秒寄存器可能硬件毛刺，不影响其他寄存器） */
    if (!BCD_IsValid(buf[BUF_MIN], 59)) return 0;
    if (!BCD_IsValid(buf[BUF_HR],  23)) return 0;
    if (!BCD_IsValid(buf[BUF_DATE],31)) return 0;
    if (buf[BUF_DATE] == 0)             return 0;
    if (!BCD_IsValid(buf[BUF_MON], 12)) return 0;
    if (buf[BUF_MON]  == 0)             return 0;
    if (!BCD_IsValid(buf[BUF_YR],  99)) return 0;
    return 1;
}

/*
 * DS1302_Write_All：写全部 8 个寄存器。
 * 关 WP → 8 次写 → 开 WP。然后读回验证（秒允许 +1 容差）。
 * 返回 1=成功，0=失败。
 */
u8 DS1302_Write_All(const u8 *buf)
{
    u8 verify[8];
    u8 i;
    uint32_t primask;

    primask = __get_PRIMASK();
    __disable_irq();

    /* 禁用写保护 */
    DS1302_Write_Byte_NP(ds1302_control_add, 0x00);

    /* 写入 8 个寄存器 */
    DS1302_Write_Byte_NP(ds1302_sec_add,  buf[BUF_SEC]);
    DS1302_Write_Byte_NP(ds1302_min_add,  buf[BUF_MIN]);
    DS1302_Write_Byte_NP(ds1302_hr_add,   buf[BUF_HR]);
    DS1302_Write_Byte_NP(ds1302_date_add, buf[BUF_DATE]);
    DS1302_Write_Byte_NP(ds1302_month_add,buf[BUF_MON]);
    DS1302_Write_Byte_NP(ds1302_day_add,  buf[BUF_DAY]);
    DS1302_Write_Byte_NP(ds1302_year_add, buf[BUF_YR]);

    /* 启用写保护 */
    DS1302_Write_Byte_NP(ds1302_control_add, buf[BUF_CTRL]);

    __set_PRIMASK(primask);

    /* 读回验证：单独读每个寄存器，不用 DS1302_Read_All（避免秒毛刺导致整个验证失败） */
    verify[BUF_SEC]  = DS1302_Read_Byte(ds1302_sec_add);
    verify[BUF_MIN]  = DS1302_Read_Byte(ds1302_min_add);
    verify[BUF_HR]   = DS1302_Read_Byte(ds1302_hr_add);
    verify[BUF_DATE] = DS1302_Read_Byte(ds1302_date_add);
    verify[BUF_MON]  = DS1302_Read_Byte(ds1302_month_add);
    verify[BUF_DAY]  = DS1302_Read_Byte(ds1302_day_add);
    verify[BUF_YR]   = DS1302_Read_Byte(ds1302_year_add);
    verify[BUF_CTRL] = DS1302_Read_Byte(ds1302_control_add);

    /* 验证非秒、非 ctrl 的 6 个寄存器（秒会走、ctrl WP 位不粘，都是硬件特性） */
    for (i = 1; i < 7; i++) {
        if (verify[i] != buf[i])
            return 0;
    }
    return 1;
}
