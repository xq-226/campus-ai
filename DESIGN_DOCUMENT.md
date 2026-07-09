# 🔧 FOC触感反馈智能旋钮 — 固件设计文档

> **项目定位**：基于 ESP32-P4 微控制器，面向视障人士的可编程力反馈交互终端  
> **核心理念**：通过软件定义物理阻尼与多模态反馈，构建全程无需视觉依赖的盲操作智能交互方案  
> **开发环境**：VS Code + PlatformIO | **框架**：Arduino + FreeRTOS  
> **版本**：v1.0.0 | **日期**：2026-07-08

---

## 一、项目文件总览

```
firmware/
├── platformio.ini                  # [构建] PlatformIO 工程配置
├── partitions.csv                  # [构建] 分区表 (支持 OTA 升级)
├── DESGIN_DOCUMENT.md              # [文档] 本设计文档
│
├── include/
│   └── config.h                    # [配置] 全局引脚定义 + 全部参数宏
│
├── data/
│   └── voices.json                 # [资源] 语音提示词库 (67条中文语音)
│
└── src/
    ├── main.cpp                    # [入口] 主程序 (setup/loop + FreeRTOS 任务创建)
    │
    ├── motor/                      # ═══ 核心模块一：可编程力反馈 ═══
    │   ├── foc_controller.h/cpp    #   [控制] FOC 电机控制器 (SimpleFOC 封装)
    │   └── haptic_effects.h/cpp    #   [效果] 可编程触觉效果库 (6 种模式 × 6 种震动)
    │
    ├── sensors/                    # ═══ 传感器层 ═══
    │   ├── as5047p.h/cpp           #   [位置] 磁编码器驱动 (14-bit, SPI)
    │   └── hx711.h/cpp             #   [压力] 压力传感器驱动 (24-bit ADC, 手势识别)
    │
    ├── audio/                      # ═══ 核心模块二：多模态反馈 ═══
    │   └── cx800_voice.h/cpp       #   [语音] 语音合成芯片驱动 (UART, 优先级队列)
    │
    ├── smart_home/                 # ═══ 核心模块三：设备联动控制 ═══
    │   └── device_control.h/cpp    #   [控制] 智能家居设备管理器 (灯光/空调/TV/音乐/通话)
    │
    ├── camera/                     # ═══ 核心模块四：智能感知 ═══
    │   ├── ov2640.h/cpp            #   [驱动] OV2640 摄像头驱动 (DVP, ESP32-Camera)
    │   ├── ocr_engine.h/cpp        #   [OCR] 文字识别引擎 (本地AI + 云端API)
    │   └── obstacle_detect.h/cpp   #   [检测] 障碍物检测器 (帧差法 + MobileNet SSD)
    │
    ├── display/                    # ═══ 人机界面 ═══
    │   └── ui_manager.h/cpp        #   [UI] LVGL 显示管理器 (高对比度无障碍设计)
    │
    ├── comm/                       # ═══ 通信层 ═══
    │   └── wifi_manager.h/cpp      #   [通信] WiFi + MQTT + BLE 三合一管理器
    │
    └── system/                     # ═══ 系统框架 ═══
        └── state_machine.h/cpp     #   [状态] 系统状态机 (11 种状态, 统一事件路由)
```

---

## 二、模块与文件详细说明

### 📁 `include/config.h` — 全局配置文件

| 配置类别 | 主要内容 | 关键宏定义 |
|---------|---------|-----------|
| **引脚定义** | 全部 30+ 个 GPIO 映射 | `PIN_MOTOR_UH`~`PIN_LCD_BL` |
| **电机参数** | 极对数/相电阻/KV值/电压电流限制 | `MOTOR_POLE_PAIRS`, `MOTOR_MAX_CURRENT` |
| **FOC控制** | 位置环/速度环/电流环 PID 参数 | `FOC_PID_P`, `FOC_VEL_PID_I` |
| **触觉参数** | 档位强度/阻尼强度/震动强度/限位力度 | `HAPTIC_DETENT_STRENGTH` |
| **智能家居** | WiFi默认SSID/MQTT服务器/最大配对设备数 | `WIFI_SSID_DEFAULT`, `MAX_PAIRED_DEVICES` |
| **语音配置** | 音量/语速 | `CX800_VOLUME_DEFAULT` |
| **摄像头** | 帧大小/JPEG质量/检测间隔 | `CAMERA_FRAME_SIZE`, `OBSTACLE_DETECT_INTERVAL` |
| **系统任务** | FreeRTOS 栈大小/优先级 | `TASK_STACK_FOC`, `TASK_PRIO_FOC` |

---

### 📁 `src/main.cpp` — 主程序入口

**文件作用**：系统启动初始化 + 创建 8 个 FreeRTOS 任务

**setup() 初始化流程**：
```
① 串口初始化 (115200)
② GPIO 初始化 (按键/LED/振动马达)
③ 消息队列创建 (旋转事件/按压事件/命令)
④ 传感器初始化 (AS5047P → HX711)
⑤ FOC 电机控制初始化
⑥ 语音芯片 CX800 初始化
⑦ 显示屏 LVGL 初始化
⑧ WiFi/MQTT/BLE 初始化
⑨ 智能家居控制器初始化
⑩ 摄像头 + OCR + 障碍检测初始化
⑪ 状态机初始化
⑫ 创建 8 个 FreeRTOS 任务
⑬ 语音播报"系统启动完成"
```

**FreeRTOS 任务分配**：

| 任务函数 | 绑定核心 | 周期 | 优先级 | 职责 |
|---------|---------|------|--------|------|
| `taskFOControl` | Core 0 | **1ms** (1kHz) | 最高 | FOC 实时控制 + 编码器读取 |
| `taskSensorRead` | Core 0 | 10ms | 高 | HX711 压力读取 + 手势检测 |
| `taskDisplayUI` | Core 1 | 30ms | 低 | LVGL 界面刷新 |
| `taskSmartHome` | Core 1 | 100ms | 中 | WiFi/MQTT/BLE 通信维护 |
| `taskAudioProcess` | Core 1 | 50ms | 中 | 语音队列播放 |
| `taskCameraAI` | Core 1 | 500ms | 中高 | OCR 识别 / 障碍检测 |
| `taskHeartbeat` | Core 1 | 1000ms | 最低 | LED 闪烁 + 状态打印 |

---

### 📁 `src/motor/foc_controller.h/.cpp` — FOC 电机控制器

**文件作用**：封装 SimpleFOC 库，实现三相无刷电机的高性能 FOC（磁场定向控制）

**硬件接口**：
| 信号 | GPIO | 说明 |
|------|------|------|
| UH/UL | GPIO4/5 | A 相上下桥臂 PWM |
| VH/VL | GPIO6/7 | B 相上下桥臂 PWM |
| WH/WL | GPIO15/16 | C 相上下桥臂 PWM |
| EN | GPIO14 | TMC6300 使能 |

**核心类**：`FOCController` (全局单例 `g_foc`)

**实现的 API**：

| 方法 | 功能说明 |
|------|---------|
| `begin()` | 三步初始化：TMC6300 6路 PWM 驱动 → AS5047P SPI 传感器 → BLDC 电机 FOC |
| `loop()` | **1kHz 高频调用**：读取角度速度 → 电流环 → 位置/速度/力矩环 → SVPWM 输出 |
| `setMode(FOCMode)` | 切换控制模式：DISABLED / TORQUE / VELOCITY / POSITION / ANGLE_OPENLOOP / VELOCITY_OPENLOOP |
| `setTargetAngle(rad)` | 位置模式：设定目标角度 |
| `setTorque(N·m)` | 力矩模式：设定目标力矩 |
| `setTargetVelocity(rad/s)` | 速度模式：设定目标速度 |
| `computeHapticTorque()` | **核心算法**：叠加触觉反馈力矩（档位吸附 + 粘滞阻尼 + 限位阻力 + 震动） |
| `computeDetentTorque()` | 正弦函数模拟磁力档位，带可调死区 |
| `computeDampingTorque()` | 粘滞阻尼：力矩 ∝ -velocity |
| `computeEndstopTorque()` | 弹簧式软限位：渐进增强阻力 |
| `computeVibrationTorque()` | 正弦波震动：80Hz 高频力矩调制 |
| `calibrateSensor()` | 传感器电角度对齐 |
| `triggerVibration(intensity, duration)` | 触发震动效果 |

**三级级联 PID 结构**：
```
位置环 (P_angle) → 速度环 (PID_velocity) → 电流环 (PID_current_q/d) → SVPWM → 电机
```

---

### 📁 `src/motor/haptic_effects.h/.cpp` — 可编程触觉效果库

**文件作用**：在 FOC 控制器之上，提供面向场景的触觉效果预设和动态调整

**核心类**：`HapticEffects` (全局单例 `g_haptics`)

**6 种应用预设** (`ApplicationPreset`)：

| 预设 | 触觉模式 | 档位数 | 应用场景 |
|------|---------|--------|---------|
| `VOLUME_CONTROL` | 有级档位 | 10 档 | 音量 0-100 调节 |
| `TEMPERATURE_SET` | 有级档位 + 限位 | 16 档 | 空调 16-32°C 温度设置 |
| `LIGHT_DIMMER` | 粘滞阻尼 | 无级 | 灯光亮度连续调节 |
| `MENU_NAVIGATION` | 大档位 + 边界限位 | 4 档 | 菜单项选择 |
| `MEDIA_SEEK` | 阻尼 + 轻档位 | 30 档 | 视频/音乐快进快退 |
| `ZOOM_CONTROL` | 精细档位 | 50 档 | 地图/图片缩放 |
| `EMERGENCY` | SOS 震动 | - | 紧急求助 |
| `FREEMODE` | 无效果 | - | 自由旋转 |

**6 种震动模式** (`VibrationConfig::Pattern`)：

| 模式 | 波形特征 | 用途 |
|------|---------|------|
| `CONSTANT` | 持续等幅震动 | 通知提醒 |
| `PULSE` | 200ms 周期脉冲 | 操作确认 |
| `RAMP_UP` | 强度递增 | 接近目标值 |
| `RAMP_DOWN` | 强度递减 | 操作完成 |
| `BUZZ` | 200ms 短蜂鸣 | 错误警告 |
| `PATTERN_SOS` | 三短三长三短 | SOS 紧急求救 |
| `PATTERN_HEARTBEAT` | 双脉冲心跳 | 系统待机提示 |

**动态调整**：
- `adjustByPressure(pressure)`：按压越重 → 档位吸附力越强
- `setLiveDetentCount(n)`：运行时动态修改档位数

---

### 📁 `src/sensors/as5047p.h/.cpp` — 磁编码器驱动

**文件作用**：AS5047P 14-bit 磁编码器的底层 SPI 驱动

**核心类**：`AS5047P` (全局单例 `g_encoder`)

| 方法 | 功能 |
|------|------|
| `begin()` | SPI 初始化 (10MHz, Mode 1) + 连接检测 |
| `update()` | **高频调用**：读取原始角度 → 转弧度 → 多圈过零检测 → 低通滤波速度估计 |
| `readAngleRadians()` | 读取当前角度 (0 ~ 2π) |
| `readAngleRaw()` | 读取原始 14-bit 值 (0 ~ 16383) |
| `getVelocity()` | 获取滤波后速度 (rad/s) |
| `getTotalAngle()` | 获取绝对多圈角度 (含转数累计) |
| `zeroCalibration()` | 零位校准 (当前位置设为零) |
| `checkConnection()` | 验证 SPI 通信 + 磁场强度诊断 |
| `spiRead(reg)` | SPI 16-bit 命令帧读写 (含偶数校验) |

**SPI 命令帧格式**：`[PARC(1bit)] [R/W(1bit)] [ADDR(14bit)]`

---

### 📁 `src/sensors/hx711.h/.cpp` — 压力传感器驱动

**文件作用**：HX711 24-bit ADC + 4 应变片惠斯通电桥，实现旋钮按压检测

**核心类**：`HX711` (全局单例 `g_hx711`)

| 方法 | 功能 |
|------|------|
| `begin()` | 等待芯片就绪 + 32 次采样零点校准 |
| `readRaw()` | 读取单次 24-bit 补码数据 |
| `readAverage(n)` | 读取 n 次平均值 (1~64) |
| `tare()` | 去皮 (设当前为零点) |
| `getValue()` | 获取去皮后读数 |
| `getPressureNormalized()` | 获取归一化压力值 (0.0 ~ 1.0) |
| `update()` | **状态机**：ADC 值 → 压力等级判定 |
| `getPressState()` | 当前按压状态：RELEASED / TOUCHING / PRESSING / PRESSED_HARD |
| `getGesture()` | 手势消费：SHORT_PRESS / LONG_PRESS / DOUBLE_PRESS |
| `getPressDuration()` | 按压持续时间 (ms) |
| `setThresholds()` | 自定义三档阈值 (触摸/按压/重压) |

**手势识别逻辑**：
```
压力 > 触摸阈值  → TOUCHING  (手指轻触)
压力 > 按压阈值  → PRESSING  (确认按压)
压力 > 重压阈值  → PRESSED_HARD (强力按压)

释放时判断持续时间:
  < 500ms     → SHORT_PRESS  (短按确认)
  > 800ms     → LONG_PRESS   (长按回主页)
  两次短按<400ms → DOUBLE_PRESS (双击紧急)
```

---

### 📁 `src/audio/cx800_voice.h/.cpp` — 语音合成驱动

**文件作用**：CX800 语音合成芯片的 UART 驱动 + 消息优先级队列

**核心类**：`CX800Voice` (全局单例 `g_voice`)

| 方法 | 功能 |
|------|------|
| `begin()` | UART1 初始化 (115200, 8N1) + 音量/语速设置 |
| `speak(text, priority)` | 非阻塞播报，按优先级入队 |
| `speakf(priority, fmt, ...)` | 格式化文本播报 |
| `speakNow(text)` | 立即播报 (阻塞当前) |
| `stop()` | 停止当前播报 |
| `update()` | 主循环：检查 busy 状态 → 处理队列下一条 |
| `setVolume(0~15)` | 音量控制 |
| `setSpeed(-3~+3)` | 语速控制 |
| `announceTemperature(c)` | 念温度："当前温度 26.0 度" |
| `announceDetentPosition(i, n)` | 念档位："第 3 项，共 12 项" |

**优先级队列机制**：
```
EMERGENCY (紧急) → 清空队列，立即打断播报
HIGH     (重要)   → 插入队首
NORMAL   (常规)   → 正常入队尾
LOW      (状态)   → 最低优先级，队列满时丢弃
```

**UART 帧格式**：`FD [LEN_H] [LEN_L] [CMD=01] [UTF8_TEXT...] 00`

**预定义语音消息** (`VoiceMessages` 命名空间)：67 条中文语音 (见 `data/voices.json`)

---

### 📁 `src/smart_home/device_control.h/.cpp` — 智能家居设备控制

**文件作用**：多设备联动控制 + 场景自动化

**核心类**：`DeviceController` (全局单例 `g_device_ctrl`)

**支持的 9 种设备类型** (`DeviceType`)：

| 设备 | 控制属性 | 可调范围 |
|------|---------|---------|
| `LIGHT` | 开关 / 亮度 / 色温 | 0-100% / 2700-6500K |
| `AIR_CONDITIONER` | 开关 / 温度 / 模式 / 风速 | 16-32°C / 制冷制热送风除湿 |
| `TELEVISION` | 开关 / 音量 / 频道 / 输入源 | 0-100 / HDMI1-4 |
| `MUSIC_PLAYER` | 播放暂停 / 音量 / 上下曲 | - |
| `PHONE` | 接听 / 挂断 / 拒接 | - |
| `SMART_PLUG` | 开关 | - |
| `FAN` | 开关 / 风速 | - |
| `CURTAIN` | 开关 (开/关/停) | - |
| `DOOR_LOCK` | 开关 (锁/解锁) | - |

**4 种场景模式**：

| 场景 | 触发 | 执行动作 |
|------|------|---------|
| `sceneArriveHome()` | 语音"回家" | 开灯 80% + 开空调 26°C + 开窗帘 |
| `sceneLeaveHome()` | 语音"离家" | 关灯 + 关空调 + 关电视 + 关风扇 |
| `sceneSleep()` | 语音"睡觉" | 关灯 + 关电视 + 空调 28°C 静音 |
| `sceneEmergency()` | 双击 / 长按 3 秒 | 开全部灯 100% + 拨打 110 |

**三通道通信**：
```
MQTT  → home/{device_id}/{command} → 局域网智能设备
HTTP  → Home Assistant REST API    → 云端联动
BLE   → GATT Characteristic        → 手机通话控制
```

---

### 📁 `src/camera/ov2640.h/.cpp` — 摄像头驱动

**文件作用**：OV2640 200 万像素摄像头的 DVP 接口驱动

**核心类**：`OV2640Camera` (全局单例 `g_camera`)

| 方法 | 功能 |
|------|------|
| `begin()` | ESP32-Camera 初始化 (DVP 8-bit, 20MHz XCLK) + 自动白平衡/曝光/增益 |
| `captureFrame()` | 捕获一帧 JPEG 图像 (返还 `camera_fb_t*`) |
| `releaseFrame()` | 释放帧缓冲区 |
| `takePhoto()` | 拍照并保存到文件系统 |
| `setFrameSize()` | 动态切换分辨率 (QQVGA → UXGA) |
| `setJpegQuality()` | JPEG 质量 0~63 (越小越清晰) |

**DVP 引脚分配**：GPIO20-27 (D0-D7), GPIO28 (PCLK), GPIO29 (VSYNC), GPIO30 (HREF)

---

### 📁 `src/camera/ocr_engine.h/.cpp` — OCR 文字识别引擎

**文件作用**：图像文字识别，支持药品说明 / 菜单 / 路牌 / 通用文档

**核心类**：`OCREngine` (全局单例 `g_ocr`)

**双模式架构**：

| 模式 | 实现方式 | 优势 |
|------|---------|------|
| **本地推理** | ESP32-P4 AI 加速器 + TFLite Micro CRNN 模型 | 离线可用，响应快 (<500ms) |
| **云端 API** | 百度 OCR / 腾讯 OCR HTTP POST | 高精度 (>92%)，支持复杂排版 |

**4 种识别模式** (`OCRMode`)：

| 模式 | 识别重点 | 典型输入 |
|------|---------|---------|
| `MEDICINE` | 药名 + 用法用量 | 药品说明书 |
| `MENU` | 菜名 + 价格 | 餐厅菜单 |
| `SIGNAGE` | 路名 + 距离 | 路牌/门牌 |
| `GENERAL` | 通用文字 | 任意文字 |

**后处理**：
- 置信度过滤 (<50% → 提示重试)
- 特定模式格式化 (药品提取名称和剂量)
- 自动语音朗读识别结果

---

### 📁 `src/camera/obstacle_detect.h/.cpp` — 障碍物检测器

**文件作用**：实时识别行进路径上的障碍物并语音告警

**核心类**：`ObstacleDetector` (全局单例 `g_obstacle`)

**两级检测流水线**：

```
摄像头帧 (QVGA 320×240)
  │
  ├── [快速通道] 帧差法运动检测
  │   └── 像素变化 > 5% → 触发深度学习
  │
  └── [精确通道] MobileNet SSD (ESP-NN AI加速)
      └── 目标检测 + 分类 + 距离估计
           │
           ▼
    方向判定 (左/右/前/左前/右前)
           │
           ▼
    < 告警距离? → 语音播报 "前方 X 厘米有障碍物"
```

**`classifyDirection()` 方向判定**：
```
物体中心 X 坐标 / 帧宽度:
  < 0.25  → LEFT       "左侧有障碍物"
  < 0.40  → FRONT_LEFT "左前方有障碍物"
  < 0.60  → FRONT      "前方有障碍物"
  < 0.75  → FRONT_RIGHT "右前方有障碍物"
  >= 0.75 → RIGHT      "右侧有障碍物"
```

**可持续监控模式**：`startMonitoring()` / `stopMonitoring()`，每 300ms 检测一次

---

### 📁 `src/display/ui_manager.h/.cpp` — LVGL 显示管理器

**文件作用**：基于 LVGL 的圆形显示屏 UI，专为视障人士设计

**核心类**：`UIManager` (全局单例 `g_ui`)

**无障碍设计原则**：
- ✅ **高对比度主题**（默认）：黑底 + 白字/黄字，弱视用户可辨识
- ✅ **大字号**：最小 18pt，标题 24pt+
- ✅ **语音为主，屏幕为辅**：所有操作有语音反馈
- ✅ **触觉配合**：档位吸附 + 震动 = 物理确认

**6 个 UI 页面**：

| 页面 | 内容 | 入口 |
|------|------|------|
| `HOME` | 状态栏(电池/WiFi/时间) + 标题"智能旋钮" | 开机/双击 |
| `DEVICE_CONTROL` | 设备列表：灯光/空调/电视/音乐 | 旋转到设备模式按确认 |
| `MUSIC_PLAYER` | 曲目信息 + 播放控制 | 音乐模式 |
| `CAMERA_VIEW` | OCR 识别结果文字显示 | 摄像头按钮 |
| `SETTINGS` | 设置项列表 | 旋转到设置按确认 |
| `EMERGENCY` | 大红色警告 + 操作提示 | 双击/长按3秒 |

---

### 📁 `src/comm/wifi_manager.h/.cpp` — 通信管理器

**文件作用**：WiFi + MQTT + BLE 三合一通信管理

**核心类**：`WiFiManager` (全局单例 `g_wifi`)

| 通信方式 | 用途 | 实现 |
|---------|------|------|
| **WiFi STA** | 连接家庭路由器 | 10 秒超时连接，30 秒自动重试 |
| **MQTT** | 智能家居设备控制 | `home/{device_id}/{cmd}` 主题发布/订阅 |
| **BLEServer** | 手机配对 + 通话控制 | GATT 服务：通话状态通知 |

**MQTT 回调链路**：
```
WiFiManager::mqttCallback()
  → DeviceController::onMqttMessage()
    → 更新设备状态 (online/power/value)
      → 语音播报状态变化
```

---

### 📁 `src/system/state_machine.h/.cpp` — 系统状态机

**文件作用**：管理系统工作模式，统一事件路由

**核心类**：`StateMachine` (全局单例 `g_state`)

**11 种系统状态及转换**：

```
                   ┌──────────────────────────────────┐
                   │            BOOTING               │
                   └──────────────┬───────────────────┘
                                  ▼
                   ┌──────────────────────────────────┐
          ┌───────│              IDLE                 │───────┐
          │        │    (主页, 旋转切换快捷模式)        │        │
          │        └──┬───┬───┬───┬───┬───┬─────────┘        │
          │           │   │   │   │   │   │                   │
    短按确认     灯光 空调 电视 音乐 摄像头 设置          双击/长按3s
          │           │   │   │   │   │   │                   │
          ▼           ▼   ▼   ▼   ▼   ▼   ▼                   ▼
   ┌──────────┐  ┌──────┬──────┬──────┬──────┐     ┌──────────────┐
   │  DEVICE  │  │LIGHT │  AC  │  TV  │MUSIC │     │  EMERGENCY   │
   │ CONTROL  │  │CTRL  │CTRL  │CTRL  │PLAYER│     │ (SOS震动+拨打)│
   │(4档选择) │  └──────┴──────┴──────┴──────┘     └──────────────┘
   └──────────┘
           │
    短按确认 → 切换设备开关
    长按 → 返回 IDLE
```

**事件处理映射**：

| 事件源 | 事件类型 | 处理方法 | 行为 |
|--------|---------|---------|------|
| 旋钮旋转 | `RotationEvent` | `onKnobRotate(delta, vel)` | 档位切换 + 控制值更新 |
| 压力按压 | `PressEvent` | `onPressGesture(gesture)` | 短按确认 / 长按返回 / 双击紧急 |
| 辅助按键 | GPIO 轮询 | `onAuxButton(id, long)` | 按键1=摄像头, 按键2=主页 |
| 语音指令 | 云端 STT | `onVoiceCommand(text)` | "开灯"/"空调26度"/"紧急救命" |
| 超时 | 5 分钟 | `update()` | 自动返回 IDLE |

**`ControlTarget` 与控制值映射**：

| 控制目标 | 旋钮方向 | 控制操作 |
|---------|---------|---------|
| `LIGHT_BRIGHTNESS` | 顺时针 | 亮度 +10% |
| `AC_TEMPERATURE` | 顺时针 | 温度 +1°C |
| `TV_VOLUME` | 顺时针 | 音量 +5 |
| `MUSIC_VOLUME` | 顺时针 | 音量 +5 |

---

## 三、数据流总览

```
┌─────────────────────────────────────────────────────────────────────┐
│                          数据流架构                                  │
│                                                                     │
│  [物理层]           [驱动层]           [逻辑层]          [应用层]     │
│                                                                     │
│  旋钮旋转 ──→ AS5047P ──→ RotationEvent ──→ StateMachine ──→ UI     │
│                     │                          │    │               │
│                     │                    角度/速度  │               │
│                     ▼                          ▼    ▼               │
│  无刷电机 ←── TMC6300 ←── FOCController ←── DeviceController       │
│     ▲               ▲          ▲                 │    │             │
│     │               │          │                 │    │             │
│  力矩输出     触觉叠加     HapticEffects          │    │             │
│                ▲                                │    │             │
│                │                                │    │             │
│  应变片  ──→ HX711 ──→ PressEvent ──────────────┘    │             │
│                                                      │             │
│  摄像头  ──→ OV2640 ──→ OCREngine ──→ OCRResult ─→ Voice          │
│                     ──→ ObstacleDetector ─→ ObstacleResult         │
│                                                      │             │
│  WiFi/BLE ──→ WiFiManager ──→ MQTT/HTTP ──→ Smart Home Devices     │
│                                                                     │
│         ┌──────────────────────────────────────────┐               │
│         │           CX800Voice (语音播报)            │               │
│         │  接收来自全部模块的语音请求，优先级排队      │               │
│         └──────────────────────────────────────────┘               │
└─────────────────────────────────────────────────────────────────────┘
```

## 四、快速查找索引

| 想要实现的功能 | 去哪个文件 |
|--------------|-----------|
| 修改 GPIO 引脚 | `include/config.h` |
| 调整电机 PID 参数 | `include/config.h` (宏) 或 `src/motor/foc_controller.cpp` (运行时) |
| 修改档位数量/强度 | `src/motor/haptic_effects.cpp` → `loadPreset()` |
| 添加新的触觉效果 | `src/motor/haptic_effects.h` → `ApplicationPreset` 枚举 |
| 添加新的震动模式 | `src/motor/haptic_effects.cpp` → `computePatternIntensity()` |
| 修改压力阈值 | `src/sensors/hx711.cpp` → `setThresholds()` |
| 添加新的语音消息 | `data/voices.json` + `src/audio/cx800_voice.h` → `VoiceMessages` |
| 添加新的智能设备类型 | `src/smart_home/device_control.h` → `DeviceType` 枚举 |
| 添加新的场景模式 | `src/smart_home/device_control.cpp` → 添加 `scene*()` 方法 |
| 修改 OCR 识别逻辑 | `src/camera/ocr_engine.cpp` |
| 修改障碍检测灵敏度 | `src/camera/obstacle_detect.cpp` → `setSensitivity()` |
| 修改 UI 样式/对比度 | `src/display/ui_manager.cpp` |
| 修改设备配对配置 | `src/comm/wifi_manager.cpp` |
| 添加新的系统状态 | `src/system/state_machine.h` → `SystemState` + `onEnterState()` |
| 修改 FreeRTOS 任务参数 | `include/config.h` (栈大小/优先级) + `src/main.cpp` (创建) |

---

> 📌 **构建命令**：`pio run -e esp32p4 -t upload`  
> 📌 **串口监视**：`pio device monitor -b 115200`  
> 📌 **原始设计参考**：[SmartKnob](https://github.com/scottbez1/smartknob) | [SimpleFOC](https://github.com/simplefoc/Arduino-FOC)
