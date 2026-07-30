# Checklist

- [ ] `bsp_stop.c/h` 文件已创建，包含 `StopMode_Enter()` 函数
- [ ] `StopMode_Enter()` 进入前关闭 OLED、拉低 ESP8266 CH_PD、关 LED、停 SysTick、停 BASIC_TIM
- [ ] `StopMode_Enter()` 调用 `PWR_EnterSTOPMode(PWR_Regulator_LowPower, PWR_STOPEntry_WFI)` 正确进入停止
- [ ] 唤醒后 SysTick 和 BASIC_TIM 恢复运行
- [ ] 唤醒后 OLED 重新初始化并恢复显示
- [ ] 唤醒后 ESP8266 重新初始化并开始联网
- [ ] 空闲超时仅在 `NET_READY` 且 `PAGE_MAIN` 时计时
- [ ] `g_last_activity_tick` 在每次 PAGE 按键和 REFRESH 按键 ISR 中更新
- [ ] 3 分钟超时后正确调用 `StopMode_Enter()`
- [ ] 进入 Stop 前修改过的阈值唤醒后保持不变（RAM 保留）
- [ ] `g_rtc_valid` 等标志唤醒后保持不变
- [ ] DS1302 时间唤醒后继续正常显示（DS1302 由电池供电不受影响）
- [ ] 任意按键（PA4-PA8）均可唤醒 MCU
- [ ] `stm32f10x_conf.h` 中 `_PWR` 宏已取消注释使能
- [ ] 工程编译 0 error 0 warning
