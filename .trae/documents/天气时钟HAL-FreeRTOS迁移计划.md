# 天气时钟项目 HAL + FreeRTOS 迁移计划

## 你的问题：DMA 怎么办？

**DMA 不管外部接线，只管芯片内部的地址搬运。** 从标准库迁移到 HAL，DMA 配置只是 API 写法不同（`DMA_Init()` → `HAL_DMA_Start()`），操作的是同一组硬件寄存器。

**但天气时钟原项目没有用 DMA。** ESP8266 用的是 USART2 IDLE 中断接收，不涉及 DMA。所以迁移这个项目不需要处理 DMA。

---

## 一、各外设驱动迁移对照

核心思路：**业务逻辑不变，只换驱动层 API。**

### 1.1 迁移难度分级

| 模块 | 难度 | 说明 |
|:---|:---:|:---|
| LED (PC13) | ★☆☆☆☆ | HAL_GPIO_TogglePin 一行搞定 |
| 按键 (PA4~PA8) | ★☆☆☆☆ | HAL_GPIO_ReadPin |
| OLED (PB10/PB11 软件I2C) | ★☆☆☆☆ | GPIO位操作完全不变，HAL_GPIO_WritePin |
| DS1302 (PB7/PB8/PB9 软件SPI) | ★☆☆☆☆ | GPIO位操作完全不变 |
| DHT11 (PA11 单总线) | ★★☆☆☆ | 依赖精确微秒延时，HAL_Delay不够细，需DWT或Timer |
| ESP8266 (USART2 PA2/PA3) | ★★★★☆ | 中断接收方式变更最大 |
| 定时器/Tick | ★★☆☆☆ | FreeRTOS 接管 SysTick |

### 1.2 逐模块对比

#### LED — 几乎不变

```c
// 原来（标准库）
#define LED1 PCout(13)
LED1 = 0;  // 亮
LED1 = 1;  // 灭

// 迁移后（HAL）
HAL_GPIO_WritePin(GPIOC, GPIO_PIN_13, GPIO_PIN_RESET);  // 亮
HAL_GPIO_WritePin(GPIOC, GPIO_PIN_13, GPIO_PIN_SET);    // 灭
// 或定义宏
#define LED1_ON()  HAL_GPIO_WritePin(GPIOC, GPIO_PIN_13, GPIO_PIN_RESET)
#define LED1_OFF() HAL_GPIO_WritePin(GPIOC, GPIO_PIN_13, GPIO_PIN_SET)
```

#### 按键 — 几乎不变

```c
// 原来
#define KEY0  PAin(5)
if(!KEY0) { ... }

// 迁移后
if(HAL_GPIO_ReadPin(GPIOA, GPIO_PIN_5) == GPIO_PIN_RESET) { ... }
```

#### OLED (软件I2C) — 完全不变

```c
// OLED 用的是 GPIO 模拟 I2C：
#define OLED_SCLK_Clr() GPIO_ResetBits(GPIOB, GPIO_Pin_10)
#define OLED_SCLK_Set() GPIO_SetBits(GPIOB, GPIO_Pin_10)

// HAL 写法几乎一样：
#define OLED_SCLK_Clr() HAL_GPIO_WritePin(GPIOB, GPIO_PIN_10, GPIO_PIN_RESET)
#define OLED_SCLK_Set() HAL_GPIO_WritePin(GPIOB, GPIO_PIN_10, GPIO_PIN_SET)
```

**OLED 驱动不需要用 HAL 硬件 I2C**——原项目用软件 I2C 就是因为简单可控，迁移时保留软件 I2C 只是换 API 名字，功能完全等价。

#### DS1302 (软件SPI) — 完全不变

```c
// 原来
#define DS1302_DATA_OUT PBout(8)
#define DS1302_DATA_IN  PBin(8)
#define DS1302_SCK  PBout(9)
#define DS1302_RST  PBout(7)
// 读写时序用 Delay_us(10) 控制

// HAL 只是把 PBout/PBin 换成 HAL_GPIO_WritePin/HAL_GPIO_ReadPin
// 微秒延时用 DWT 或 Timer 微秒计数代替原来的 SysTick 延时
```

#### DHT11 — 关键在微秒延时

原项目用的 `Delay_us()` 依赖 SysTick，迁移到 FreeRTOS 后 SysTick 被 RTOS 接管。需要换一种微秒延时方式：

**方案：用 DWT (Data Watchpoint and Trace) 的 CYCCNT 计数器。**

```c
// DWT 延时（72MHz时1us = 72个时钟周期）
void DWT_Delay_us(uint32_t us)
{
    uint32_t start = DWT->CYCCNT;
    uint32_t ticks = us * (SystemCoreClock / 1000000);
    while((DWT->CYCCNT - start) < ticks);
}
```

这个方案精确、不依赖中断、FreeRTOS 兼容。**DHT11 的时序逻辑（拉低18ms、读40位数据）完全保留原代码，只换延时函数。**

#### ESP8266 (USART2) — 最大的迁移难点

这是整个迁移中最复杂的部分。原因：

**原来的接收方式：**
```c
// stm32f10x_it.c — 使能了 RXNE + IDLE 两个中断
USART_ITConfig(macESP8266_USARTx, USART_IT_RXNE, ENABLE);
USART_ITConfig(macESP8266_USARTx, USART_IT_IDLE, ENABLE);

// ISR 中直接操作寄存器
void USART2_IRQHandler(void)
{
    if(USART_GetITStatus(USART2, USART_IT_RXNE)) {
        ucCh = USART_ReceiveData(USART2);
        strEsp8266_Fram_Record.Data_RX_BUF[...] = ucCh;
    }
    if(USART_GetITStatus(USART2, USART_IT_IDLE)) {
        strEsp8266_Fram_Record.InfBit.FramFinishFlag = 1;
        ucCh = USART_ReceiveData(USART2);  // 清IDLE标志
        ucTcpClosedFlag = strstr(..., "CLOSED\r\n") ? 1 : 0;
    }
}
```

**HAL 库的接收方式：**
```
HAL_UART_Receive_IT() → 每收到一个字节进中断 → HAL_UART_IRQHandler() →
→ 存入 huart.pRxBuffPtr → 收满指定数量 → HAL_UART_RxCpltCallback()
```

HAL 的 UART 中断接收需要一个"预知长度"——你得告诉它收多少个字节才回调。但 ESP8266 的响应长度是不固定的。

**HAL 没有原生支持 IDLE 中断检测**——在 STM32F1 的 HAL 中，`HAL_UARTEx_ReceiveToIdle_IT()` 不可用（这个 API 是后来版本加的）。

**解决方案：自写 USART2_IRQHandler，绕开 HAL 的 UART 接收框架。**

```c
// 用 HAL 初始化 USART2（引脚、时钟、波特率、NVIC）
// 但 ISR 自己写，保留原来的逻辑
void USART2_IRQHandler(void)
{
    if(__HAL_UART_GET_FLAG(&huart2, UART_FLAG_RXNE)) {
        uint8_t ch = (uint8_t)(huart2.Instance->DR & 0xFF);
        if(g_esp8266_rx_len < RX_BUF_MAX_LEN - 1)
            g_esp8266_rx_buf[g_esp8266_rx_len++] = ch;
        __HAL_UART_CLEAR_FLAG(&huart2, UART_FLAG_RXNE);
    }
    if(__HAL_UART_GET_FLAG(&huart2, UART_FLAG_IDLE)) {
        g_esp8266_frame_ready = 1;
        (void)huart2.Instance->DR;  // 读DR清IDLE标志
        __HAL_UART_CLEAR_FLAG(&huart2, UART_FLAG_IDLE);
    }
}
```

**这本质上是 HAL 初始化 + 自定义 ISR 的混合方案。** 在工业项目中很常见——HAL 负责"配好硬件"，ISR 自己写保证性能和可控性。

**ESP8266 发送部分：** 原代码用的也是阻塞发送（`ESP8266_Cmd()` → `Delay_ms()` → 检查响应）。迁移后可以保留同样的逻辑，只是把 `USART_SendData()` 换成 HAL 的 `HAL_UART_Transmit()` 或直接写 `huart2.Instance->DR`。

---

## 二、分步最小验证计划（10步）

每步只做一件事，验证通过再做下一步。你已经验证过硬件没问题，所以每步只验证**新写的代码功能是否正常**。

---

### 第1步：CubeMX 骨架 + LED 闪烁

**操作：**
- STM32CubeMX 选择 STM32F103C8T6
- 配置时钟：HSE 8MHz → PLL → 72MHz
- 配置 PC13 为 GPIO_Output
- 生成 Keil MDK 工程（HAL 库）
- main.c 中加入 LED 闪烁代码

**验证目标：**
```
烧录后，PC13 的 LED 以 500ms 间隔闪烁。
```

**代码量：** 约 5 行新增代码

**通过标准：** LED 规律闪烁 → 芯片、时钟、下载器、HAL 工程骨架全部正常。

---

### 第2步：OLED 点亮

**操作：**
- CubeMX 配置 PB10、PB11 为 GPIO_Output
- 移植原项目的 `oled.c` / `oledfont.h`
- 把 `GPIO_ResetBits/SetBits` 换成 `HAL_GPIO_WritePin`
- I2C 延时用 `HAL_Delay(1)` 代替原来的 `Delay_1ms()`
- main 中初始化 OLED 并显示 "Hello"

**验证目标：**
```
烧录后，OLED 屏幕中央显示 "Hello"。
```

**代码量：** 复制 oled.c + oledfont.h，全局替换 GPIO API

**通过标准：** OLED 有显示 → PB10/PB11 GPIO 输出正常，I2C 时序正确。

---

### 第3步：DHT11 温湿度

**操作：**
- CubeMX 配置 PA11 为 GPIO_Output（初始）
- 实现 DWT 微秒延时函数
- 移植原项目的 `DHT11.c`，替换延时和 GPIO API
- main 中循环读 DHT11，OLED 显示温度湿度数值

**关键修改：**
```c
// 原来
#define DHT11_DQ_OUT PAout(11)
Delay_us(30);

// 迁移后
#define DHT11_DQ_OUT_H() HAL_GPIO_WritePin(GPIOA, GPIO_PIN_11, GPIO_PIN_SET)
#define DHT11_DQ_OUT_L() HAL_GPIO_WritePin(GPIOA, GPIO_PIN_11, GPIO_PIN_RESET)
DWT_Delay_us(30);
```

**验证目标：**
```
烧录后，OLED 上显示实时温湿度数字，用手指摸传感器数值有变化。
```

**代码量：** 约 80 行（DWT 延时 + DHT11 驱动改写）

**通过标准：** 温湿度数字变化 → DHT11 单总线时序正确，DWT 微秒延时可用。

---

### 第4步：DS1302 时钟

**操作：**
- CubeMX 配置 PB7/PB8/PB9 为 GPIO_Output
- 移植原项目的 `ds1302.c`，替换 GPIO API 和微秒延时
- 在 main 中初始化 DS1302，写一个固定时间，再读出来显示在 OLED 上

**验证目标：**
```
烧录后，OLED 显示"年:26 月:06 日:22 时:00 分:00 秒:00"，
且秒数在跳动。
```

**代码量：** 约 120 行（DS1302 驱动改写）

**通过标准：** 秒数持续跳动 → DS1302 三线通信正常，BCD 编解码正确。

---

### 第5步：按键检测

**操作：**
- CubeMX 配置 PA5/PA6/PA7/PA8 为 GPIO_Input 上拉
- 改造按键扫描为非阻塞（消抖用定时器计数，不用 while 死等）
- 按 KEY0 → OLED 显示 "KEY0"，按 KEY1 → 显示 "KEY1"

**关键：原项目的按键是阻塞的：**
```c
// 原来（会卡死CPU）
if(!KEY0){
    while(!KEY0);  // 死等释放
    // ...
}
```

**迁移后改为非阻塞：**
```c
// 记录上次状态，检测下降沿
static uint8_t key0_last = 1;
uint8_t key0_now = HAL_GPIO_ReadPin(GPIOA, GPIO_PIN_5);
if(key0_last && !key0_now) {  // 下降沿 = 按下
    // 处理按键事件
}
key0_last = key0_now;
```

**验证目标：**
```
按不同按键，OLED 显示对应的按键编号。
```

**代码量：** 约 50 行

**通过标准：** 按键响应正确 → GPIO 输入正常，非阻塞扫描逻辑正确。

---

### 第6步：ESP8266 AT 指令测试

**操作：**
- CubeMX 配置 USART2（PA2=TX, PA3=RX, 115200, 使能中断）
- CubeMX 配置 PA12 为 GPIO_Output（ESP8266 CH_PD）
- CubeMX 配置 PA11 为 GPIO_Output（ESP8266 RST，与DHT11共用）
- 自写 USART2_IRQHandler（按上面 1.2 节的方案）
- 发送 "AT\r\n"，检查是否收到 "OK"
- 串口1（PA9/PA10）打印调试日志

**验证目标：**
```
烧录后，串口助手看到：
  > AT
  < OK
说明 ESP8266 通信正常。
```

**代码量：** 约 200 行（USART2 初始化 + ISR + AT测试函数）

**通过标准：** 串口1 打印 "AT OK" → ESP8266 UART 通信正常。

---

### 第7步：ESP8266 连接 WiFi + 获取时间

**操作：**
- 移植 WiFi 连接逻辑（`ESP8266_JoinAP` 等）
- 移植 `GetTime()` 函数（HTTP 请求 nowapi.com）
- 修复：加超时保护（原来的 while(time_flag) 没有超时）
- 修复：用 strstr 定位 JSON key 替代硬编码字节偏移
- 把获取到的时间写入 DS1302

**验证目标：**
```
烧录后，ESP8266 连上 WiFi，获取网络时间，写入 DS1302，
OLED 显示正确的时间。
```

**代码量：** 约 300 行（ESP8266 AT 驱动 + GetTime 重写）

**通过标准：** OLED 显示当前正确时间 → 网络通信 + 时间解析 + DS1302 写入全链路通。

---

### 第8步：获取天气

**操作：**
- 移植 `GetWeather()` 函数
- 替换心知天气 API key（用户自己注册）
- 用数组查表替代 38 个 case 的 switch

```c
// 原来：472-752行，38个case
// 迁移后：
typedef struct { uint8_t code; const char* chinese[5]; } weather_entry_t;
weather_entry_t weather_table[] = {
    {0,  {"晴","","","",NULL}},
    {4,  {"多","云","","",NULL}},
    {10, {"阵","雨","","",NULL}},
    // ...
};
// 遍历找匹配 → 循环调用 OLED_ShowCHinese
```

**验证目标：**
```
按下 KEY2，OLED 上显示当前天气（如"多云"）。
```

**代码量：** 约 100 行（重写后比原来少 200 行）

**通过标准：** 显示正确天气 → HTTP + JSON 解析 + OLED 显示天气通。

---

### 第9步：加入 FreeRTOS

**操作：**
- CubeMX 中勾选 FreeRTOS（CMSIS_V2）
- 创建 3 个任务：

```c
Task1 (优先级3, 10ms):  Task_Display    → OLED刷新界面
Task2 (优先级2, 100ms): Task_Sensor     → DHT11采集 + 报警判断  
Task3 (优先级1, 1s):    Task_Network    → 网络心跳 + 时间同步
```

- 用队列传递按键事件：按键 ISR 或扫描任务 → `xQueueSend` → UI任务 `xQueueReceive`
- 用互斥量保护 OLED 显示（两个任务可能同时写屏）
- 用信号量同步 DHT11 采集完成事件

**验证目标：**
```
系统启动后，三个任务同时运行：
- OLED 持续刷新时间
- 温湿度实时更新
- 按键切换模式流畅无卡顿
- 对比 FreeRTOS 版本和裸机版本，OLED 刷新更流畅（不会因为 DHT11 采集而卡屏）
```

**代码量：** 约 150 行（任务创建 + IPC）

**通过标准：** 多任务运行，界面不卡。用 RTOS 的 Task List 调试功能能看到三个任务在切换。

---

### 第10步：状态机 + 整合

**操作：**
- 用事件驱动的状态机重构应用层：

```c
typedef enum {
    STATE_INIT,
    STATE_WIFI_CONNECTING,
    STATE_MAIN_DISPLAY,
    STATE_SETTINGS,
    STATE_ERROR
} app_state_t;

typedef enum {
    EVT_WIFI_OK,
    EVT_WIFI_FAIL,
    EVT_KEY_ENTER,
    EVT_KEY_EXIT,
    EVT_TIME_UPDATE,
    EVT_WEATHER_UPDATE,
    EVT_SENSOR_ALARM
} app_event_t;

void app_state_machine(app_event_t event) {
    switch(g_state) {
        case STATE_INIT:
            if(event == EVT_WIFI_OK)  → STATE_MAIN_DISPLAY
            if(event == EVT_WIFI_FAIL) → STATE_ERROR
            break;
        case STATE_MAIN_DISPLAY:
            if(event == EVT_KEY_ENTER) → STATE_SETTINGS
            break;
        case STATE_SETTINGS:
            if(event == EVT_KEY_EXIT) → STATE_MAIN_DISPLAY
            break;
    }
}
```

**验证目标：**
```
完整功能演示：上电 → WiFi连接中 → 桌面(时间+天气+温湿度) 
→ 按键进设置 → 调阈值 → 退出 → 桌面。所有状态切换流畅。
```

**代码量：** 约 200 行（状态机框架）

**通过标准：** 所有功能正常，状态切换有明确的事件驱动逻辑。

---

## 三、迁移总结

| 步骤 | 内容 | 代码量 | 可独立验证 | 依赖上一步 |
|:---:|:---|:---:|:---:|:---:|
| 1 | CubeMX + LED | 5行 | ? | — |
| 2 | OLED | 全局替换 | ? | 1 |
| 3 | DHT11 | 80行 | ? | 2 |
| 4 | DS1302 | 120行 | ? | 2 |
| 5 | 按键 | 50行 | ? | 2 |
| 6 | ESP8266 AT | 200行 | ? | 2 |
| 7 | WiFi+时间 | 300行 | ? | 4+6 |
| 8 | 天气 | 100行 | ? | 7 |
| 9 | FreeRTOS | 150行 | ? | 5+6+8 |
| 10 | 状态机整合 | 200行 | ? | 9 |

**总计新增/改写代码：约 1200 行。** 其中大量代码是原驱动逻辑的翻译（换API名），真正新写的是状态机框架和 RTOS 任务划分。

---

*制定日期：2026-06-22*
