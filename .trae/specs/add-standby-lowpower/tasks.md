# Tasks

- [ ] Task 1: 创建 `bsp_stop.c/h` 模块 — Stop 模式底层封装
  - [ ] SubTask 1.1: 封装 `StopMode_Enter()` 函数 — 关外设 → `PWR_EnterSTOPMode()` → 唤醒后恢复外设
  - [ ] SubTask 1.2: 函数内部：关 OLED、关 ESP8266 CH_PD、关 LED、停 SysTick、停 BASIC_TIM
  - [ ] SubTask 1.3: 唤醒后恢复：开 SysTick、开 BASIC_TIM、重新初始化 OLED、重新初始化 ESP8266

- [ ] Task 2: 修改 `app.c` / `app.h` — 空闲超时检测和 Stop 触发
  - [ ] SubTask 2.1: 在 `app.h` 中新增 `STOP_TIMEOUT_TICK` 宏（3 分钟 = 18000，10ms 单位）
  - [ ] SubTask 2.2: 在 `app.c` 中新增 `g_last_activity_tick` 全局变量，初始化为 0
  - [ ] SubTask 2.3: 在 `App_Run()` 每 100ms 循环中检测超时条件（NET_READY + PAGE_MAIN + 超时）
  - [ ] SubTask 2.4: 超时后调用 `StopMode_Enter()`

- [ ] Task 3: 修改 `stm32f10x_it.c` — 按键 ISR 增加活动时间戳更新
  - [ ] 在 `EXTI4_IRQHandler`（REFRESH 键）和 `EXTI9_5_IRQHandler`（PAGE 键）中更新 `g_last_activity_tick`

- [ ] Task 4: 确保工程编译通过，PWR 库已加入
  - [ ] 检查 `stm32f10x_conf.h` 中 PWR 模块是否已使能
  - [ ] 编译验证无错误

# Task Dependencies
- Task 2 依赖 Task 1（需要 `StopMode_Enter()`）
- Task 2 依赖 Task 3（需要 `g_last_activity_tick` 更新）
- Task 3 可与 Task 1 并行
- Task 4 在所有代码修改后执行
