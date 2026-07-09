/**
 * @file config.h
 * @brief FOC触感反馈智能旋钮 - 全局配置与引脚定义
 *
 * 本项目基于 ESP32-P4 微控制器，面向视障人士的可编程力反馈交互终端。
 * 通过软件定义物理阻尼与多模态反馈技术，构建全程无需视觉依赖的盲操作智能交互方案。
 *
 * 硬件平台:
 *   - 主控: ESP32-P4 (原设计ESP32-S3, 升级用于更强算力支撑AI推理)
 *   - 电机驱动: TMC6300-LA (三相无刷电机FOC驱动, 支持1S锂电池)
 *   - 磁编码器: AS5047P (14-bit SPI, 用于FOC位置环反馈)
 *   - 语音芯片: CX800 (UART控制, 支持中文语音合成)
 *   - 压力传感器: HX711 + 4x应变片 (按压检测, 24-bit ADC)
 *   - 摄像头: OV2640 (200万像素DVP, 文字识别/障碍检测)
 *   - 显示屏: 圆形LCD/OLED (SPI接口)
 */

#ifndef CONFIG_H
#define CONFIG_H

#include <Arduino.h>

// ============================================================
// 目标平台选择
// ============================================================
// #define PLATFORM_ESP32S3
#define PLATFORM_ESP32P4

// ============================================================
// 版本信息
// ============================================================
#define FIRMWARE_VERSION        "1.0.0"
#define FIRMWARE_NAME           "SmartKnob_Haptic"
#define FIRMWARE_BUILD_DATE     __DATE__

// ============================================================
// 调试配置
// ============================================================
#define DEBUG_ENABLE            1
#define DEBUG_SERIAL            Serial
#define DEBUG_BAUD              115200

#if DEBUG_ENABLE
  #define DEBUG_PRINT(x)        DEBUG_SERIAL.print(x)
  #define DEBUG_PRINTLN(x)      DEBUG_SERIAL.println(x)
  #define DEBUG_PRINTF(...)     DEBUG_SERIAL.printf(__VA_ARGS__)
#else
  #define DEBUG_PRINT(x)
  #define DEBUG_PRINTLN(x)
  #define DEBUG_PRINTF(...)
#endif

// ============================================================
// GPIO 引脚定义 (ESP32-P4)
// ============================================================

// --- TMC6300 电机驱动 (6路PWM) ---
// 三相无刷电机驱动: A相(U), B相(V), C相(W), 每相有上下桥臂
#define PIN_MOTOR_UH            4       // A相上桥臂 PWM (MCPWM Timer0 CHA)
#define PIN_MOTOR_UL            5       // A相下桥臂 PWM (MCPWM Timer0 CHB)
#define PIN_MOTOR_VH            6       // B相上桥臂 PWM (MCPWM Timer1 CHA)
#define PIN_MOTOR_VL            7       // B相下桥臂 PWM (MCPWM Timer1 CHB)
#define PIN_MOTOR_WH            15      // C相上桥臂 PWM (MCPWM Timer2 CHA)
#define PIN_MOTOR_WL            16      // C相下桥臂 PWM (MCPWM Timer2 CHB)
#define PIN_MOTOR_ENABLE        14      // 电机使能 (TMC6300 EN pin)

// --- AS5047P 磁编码器 (SPI2) ---
#define PIN_ENC_CS              10      // SPI片选
#define PIN_ENC_SCK             12      // SPI时钟
#define PIN_ENC_MISO            13      // SPI数据(读) - 主入从出
#define PIN_ENC_MOSI            11      // SPI数据(写) - 主出从入

// --- HX711 压力传感器 ---
#define PIN_HX711_SCK           8       // 时钟信号
#define PIN_HX711_DOUT          9       // 数据输出 (24-bit ADC)

// --- CX800 语音芯片 (UART1) ---
#define PIN_CX800_TX            17      // UART1 发送 -> CX800 RX
#define PIN_CX800_RX            18      // UART1 接收 -> CX800 TX
#define PIN_CX800_BUSY          19      // CX800 忙信号 (可选)

// --- OV2640 摄像头 (DVP 8-bit) ---
#define PIN_CAM_D0              20      // Y2
#define PIN_CAM_D1              21      // Y3
#define PIN_CAM_D2              22      // Y4
#define PIN_CAM_D3              23      // Y5
#define PIN_CAM_D4              24      // Y6
#define PIN_CAM_D5              25      // Y7
#define PIN_CAM_D6              26      // Y8
#define PIN_CAM_D7              27      // Y9
#define PIN_CAM_PCLK            28      // 像素时钟
#define PIN_CAM_VSYNC           29      // 帧同步
#define PIN_CAM_HREF            30      // 行同步
#define PIN_CAM_XCLK            31      // 主时钟输出 (20MHz)
#define PIN_CAM_SDA             32      // SCCB 数据
#define PIN_CAM_SCL             33      // SCCB 时钟
#define PIN_CAM_RESET           -1      // 摄像头复位 (可选)
#define PIN_CAM_PWDN            -1      // 摄像头掉电 (可选)

// --- 圆形显示屏 (SPI3) ---
#define PIN_LCD_CS              34      // SPI片选
#define PIN_LCD_DC              35      // 数据/命令选择
#define PIN_LCD_SCK             36      // SPI时钟
#define PIN_LCD_MOSI            37      // SPI数据
#define PIN_LCD_MISO            -1      // 仅写
#define PIN_LCD_RST             39      // 显示屏复位
#define PIN_LCD_BL              40      // 背光控制 (PWM)

// --- 用户交互 ---
#define PIN_BTN_CENTER          0       // 中心按键 (多功能)
#define PIN_BTN_AUX1            1       // 辅助按键1
#define PIN_BTN_AUX2            2       // 辅助按键2
#define PIN_LED_RGB             38      // RGB LED (WS2812/NeoPixel)

// --- 振动马达 ---
#define PIN_VIBRATION_MOTOR     42      // 振动马达 PWM

// --- I2C 总线 (通用) ---
#define PIN_I2C_SDA             47      // I2C 数据
#define PIN_I2C_SCL             48      // I2C 时钟

// --- USB Type-C ---
#define PIN_USB_DN              -1      // USB D- (内部)
#define PIN_USB_DP              -1      // USB D+ (内部)

// ============================================================
// 电机控制参数
// ============================================================
#define MOTOR_POLE_PAIRS        7       // 电机极对数 (需根据实际电机调整)
#define MOTOR_PHASE_RESISTANCE  10.0f   // 相电阻 (mOhm, 需实测)
#define MOTOR_KV_RATING         1800    // KV值
#define MOTOR_MAX_VOLTAGE       3.3f    // 最大供电电压 (1S锂电池 ~3.7V经LDO)
#define MOTOR_MAX_CURRENT       0.5f    // 最大电流 (A)
#define MOTOR_PWM_FREQUENCY     25000   // PWM频率 (Hz, 超声波避免噪声)
#define MOTOR_VOLTAGE_LIMIT     3.0f    // 电压限制
#define MOTOR_CURRENT_LIMIT     0.4f    // 电流限制

// ============================================================
// FOC 控制参数
// ============================================================
#define FOC_PID_P               5.0f    // 位置环 P 增益
#define FOC_PID_I               0.5f    // 位置环 I 增益
#define FOC_PID_D               0.01f   // 位置环 D 增益
#define FOC_PID_RAMP            1000.0f // 位置环斜坡 (rad/s)
#define FOC_VEL_PID_P           0.5f    // 速度环 P 增益
#define FOC_VEL_PID_I           10.0f   // 速度环 I 增益
#define FOC_VEL_PID_D           0.0f    // 速度环 D 增益
#define FOC_VEL_PID_RAMP        500.0f  // 速度环斜坡

// ============================================================
// 触觉反馈参数 (可编程)
// ============================================================
#define HAPTIC_DETENT_STRENGTH  0.3f    // 档位阻力强度 (0.0~1.0)
#define HAPTIC_DAMPING_STRENGTH 0.15f   // 阻尼强度 (0.0~1.0)
#define HAPTIC_VIBRATION_INTENSITY 0.4f // 震动强度 (0.0~1.0)
#define HAPTIC_LIMIT_STRENGTH   0.8f    // 限位阻力强度 (0.0~1.0)
#define HAPTIC_DEFAULT_DETENTS  12      // 默认档位数
#define HAPTIC_DETENT_WIDTH     0.05f   // 档位宽度 (弧度)

// ============================================================
// 智能家居配置
// ============================================================
#define WIFI_SSID_DEFAULT       "SmartKnob"
#define WIFI_PASS_DEFAULT       "12345678"
#define MQTT_BROKER_DEFAULT     "mqtt.local"
#define MQTT_PORT_DEFAULT       1883
#define MAX_PAIRED_DEVICES      20      // 最多配对的智能设备

// ============================================================
// 语音配置
// ============================================================
#define CX800_VOLUME_DEFAULT    8       // 默认音量 (0~15)
#define CX800_VOLUME_MAX        15
#define VOICE_SPEED_DEFAULT     0       // 语速 (0=正常)

// ============================================================
// 摄像头/AI配置
// ============================================================
#define CAMERA_FRAME_SIZE       FRAMESIZE_UXGA    // 1600x1200
#define CAMERA_JPEG_QUALITY     10      // JPEG质量 (0~63, 越小越高)
#define OCR_MAX_TEXT_LENGTH     500     // OCR结果最大长度
#define OBSTACLE_DETECT_INTERVAL 300   // 障碍检测间隔 (ms)

// ============================================================
// 系统配置
// ============================================================
#define MAIN_LOOP_INTERVAL      1       // 主循环间隔 (ms)
#define FOC_LOOP_INTERVAL       0.5     // FOC控制循环 (ms)
#define UI_UPDATE_INTERVAL      30      // 界面刷新间隔 (ms)
#define SENSOR_READ_INTERVAL    10      // 传感器读取间隔 (ms)
#define HEARTBEAT_INTERVAL      1000    // 心跳间隔 (ms)

// ============================================================
// 显示屏配置
// ============================================================
#define LCD_WIDTH               240
#define LCD_HEIGHT              240
#define LCD_PIXEL_FORMAT        LV_COLOR_FORMAT_RGB565
#define LCD_BUF_SIZE            (LCD_WIDTH * LCD_HEIGHT / 10)

// ============================================================
// FreeRTOS 配置
// ============================================================
#define TASK_STACK_FOC          8192    // FOC控制任务栈
#define TASK_STACK_AUDIO        4096    // 音频任务栈
#define TASK_STACK_SMARTHOME    6144    // 智能家居任务栈
#define TASK_STACK_CAMERA       8192    // 摄像头AI任务栈
#define TASK_STACK_DISPLAY      6144    // 显示任务栈
#define TASK_PRIO_FOC           5       // FOC最高优先级
#define TASK_PRIO_AUDIO         3
#define TASK_PRIO_SMARTHOME     2
#define TASK_PRIO_CAMERA        4
#define TASK_PRIO_DISPLAY       1

#endif // CONFIG_H
