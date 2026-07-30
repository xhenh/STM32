# 低功耗停止模式 Spec

## Why
当前系统在 `App_Run()` 中持续全速运行（OLED 常亮、ESP8266 保持连接、MCU 不休眠），电池供电场景下功耗过高。加入停止模式后，网络就绪且用户无操作时 MCU 进入 STM32F103 停止模式（~20μA），所有时钟停止，OLED 和 ESP8266 断电。按下任意按键通过 EXTI 唤醒，从停止处继续运行。

## What Changes
- 新增停止模式进入逻辑：网络就绪 + PAGE_MAIN 页面 + 3 分钟无按键操作 → 进入 Stop
- 利用现有 5 个按键（PA4-PA8）的 EXTI 中断线作为唤醒源，无需额外硬件
- 进入前关闭 OLED、拉低 ESP8266 CH_PD 断电、关闭 LED
- 唤醒后重新初始化被关闭的外设（OLED、ESP8266、DHT11），恢复显示
- **无需 BKP**：Stop 模式 RAM 保留，阈值和时间状态不丢失
- 进入前需将 SysTick 和 BASIC_TIM 暂停，唤醒后恢复

## Impact
- Affected specs: 无现有 spec
- Affected code: `User/main.c`, `User/app/app.c`, `User/app/app.h`, `User/stm32f10x_it.c`, `User/bsp_SysTick.c`
- 新增文件: `User/bsp_stop.c`, `User/bsp_stop.h`

## ADDED Requirements

### Requirement: 按键空闲超时检测
系统 SHALL 在 PAGE_MAIN 页面、网络就绪后，跟踪用户最后一次按键时间，3 分钟无任何按键操作后触发停止模式进入。

#### Scenario: 正常超时进入停止
- **GIVEN** 系统处于 PAGE_MAIN、`g_net_state == NET_READY`
- **WHEN** 距离最后一次按键（PAGE/REFRESH）超过 3 分钟
- **THEN** 系统调用停止模式进入流程

#### Scenario: 设置页面不进入停止
- **GIVEN** 系统处于 PAGE_SETTINGS
- **WHEN** 无论空闲多久
- **THEN** 系统不进入停止模式

#### Scenario: 网络未就绪不进入停止
- **GIVEN** `g_net_state != NET_READY`
- **WHEN** 无论空闲多久
- **THEN** 系统不进入停止模式

### Requirement: 停止模式进入
系统 SHALL 在进入 Stop 模式前关闭高功耗外设，然后调用 `PWR_EnterSTOPMode()` 停止所有时钟。

#### Scenario: 外设关闭
- **WHEN** 停止模式进入流程触发
- **THEN** OLED 清屏关闭显示
- **AND** 拉低 ESP8266 CH_PD 引脚（断电）
- **AND** 关闭所有 LED
- **AND** 暂停 SysTick（`SysTick->CTRL &= ~SysTick_CTRL_ENABLE_Msk`）
- **AND** 暂停 BASIC_TIM（`TIM_Cmd(BASIC_TIM, DISABLE)`）

#### Scenario: PWR 进入 Stop
- **WHEN** 外设关闭完成
- **THEN** 调用 `PWR_EnterSTOPMode(PWR_Regulator_LowPower, PWR_STOPEntry_WFI)`
- **AND** CPU 停时钟，唤醒后从 WFI 下一行继续执行

### Requirement: 任意按键 EXTI 唤醒
系统 SHALL 利用现有 5 个按键（PA4-REFRESH, PA5-SET, PA6-UP, PA7-DOWN, PA8-PAGE）的 EXTI 中断线作为停止模式唤醒源。

#### Scenario: 按键唤醒
- **GIVEN** 系统处于 Stop 模式
- **WHEN** 用户按下任意按键（PA4-PA8 任意一个）
- **THEN** EXTI 中断唤醒 MCU，继续执行

### Requirement: 唤醒后外设恢复
系统 SHALL 在从 Stop 唤醒后，重新初始化被关闭的外设并恢复正常运行。

#### Scenario: 唤醒后恢复
- **GIVEN** MCU 刚从 Stop 唤醒
- **WHEN** 继续执行 `App_Run()` 中的恢复代码
- **THEN** 恢复 SysTick（`SysTick->CTRL |= SysTick_CTRL_ENABLE_Msk`）
- **AND** 恢复 BASIC_TIM（`TIM_Cmd(BASIC_TIM, ENABLE)`）
- **AND** 重新初始化 OLED 显示
- **AND** 重新初始化 ESP8266（拉高 CH_PD，重新联网）
- **AND** `time_i` 继续累加不受影响（TIM 恢复后继续计数）

#### Scenario: 阈值和状态保持不变
- **GIVEN** 进入 Stop 前用户修改了阈值
- **WHEN** 从 Stop 唤醒后
- **THEN** `g_temp_high/low`、`g_humi_high/low`、`g_rtc_valid` 等全局变量值不变
- **AND** DS1302 走时正常（电池供电不受影响）
