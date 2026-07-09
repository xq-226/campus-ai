/**
 * @file main.cpp
 * @brief FOC触感反馈智能旋钮 - 主程序入口
 *
 * 基于 ESP32-P4 微控制器，面向视障人士的可编程力反馈交互终端。
 *
 * 四大核心功能:
 *   1. 可编程力反馈交互 (FOC电机 + AS5047P + TMC6300)
 *   2. 多设备联动控制 (MQTT/BLE 智能家居)
 *   3. 多模态状态反馈 (触觉+语音+震动)
 *   4. 摄像头辅助智能感知 (OCR + 障碍物检测)
 *
 * 任务划分:
 *   - Core 0: FOC控制 (高频 1kHz) / 传感器读取
 *   - Core 1: 显示UI / 通信 / AI推理 / 音频
 */

#include <Arduino.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include <freertos/queue.h>
#include <freertos/semphr.h>

#include "include/config.h"
#include "motor/foc_controller.h"
#include "motor/haptic_effects.h"
#include "sensors/as5047p.h"
#include "sensors/hx711.h"
#include "audio/cx800_voice.h"
#include "smart_home/device_control.h"
#include "camera/ov2640.h"
#include "camera/ocr_engine.h"
#include "camera/obstacle_detect.h"
#include "display/ui_manager.h"
#include "comm/wifi_manager.h"
#include "system/state_machine.h"

// ============================================================
// 硬件实例
// ============================================================
AS5047P g_encoder(PIN_ENC_CS);
HX711 g_hx711(PIN_HX711_SCK, PIN_HX711_DOUT);
OV2640Camera g_camera;
OCREngine g_ocr(g_camera);
ObstacleDetector g_obstacle(g_camera);
HapticEffects g_haptics(g_foc);

// ============================================================
// FreeRTOS 消息队列
// ============================================================
QueueHandle_t g_rotation_queue;    // 旋钮旋转事件
QueueHandle_t g_press_queue;       // 按压事件
QueueHandle_t g_command_queue;     // 通用命令

struct RotationEvent {
    float delta_angle;
    float velocity;
};

struct PressEvent {
    int gesture;  // PressGesture enum value
};

// ============================================================
// FOC控制任务 (Core 0, 最高优先级 1kHz)
// ============================================================
void taskFOControl(void* param) {
    TickType_t last_wake = xTaskGetTickCount();
    const TickType_t period = pdMS_TO_TICKS(1); // 1ms = 1kHz

    DEBUG_PRINTLN("[Task] FOC task started.");

    while (1) {
        vTaskDelayUntil(&last_wake, period);

        // 读取编码器
        g_encoder.update();

        // 运行FOC控制
        g_foc.loop();

        // 更新触觉效果
        g_haptics.update();

        // 发布旋转事件到主任务
        float delta = g_encoder.getTotalAngle(); // 使用累计角度
        float vel = g_encoder.getVelocity();
        RotationEvent evt = {delta, vel};
        xQueueSend(g_rotation_queue, &evt, 0);
    }
}

// ============================================================
// 传感器读取任务 (Core 0)
// ============================================================
void taskSensorRead(void* param) {
    TickType_t last_wake = xTaskGetTickCount();
    const TickType_t period = pdMS_TO_TICKS(SENSOR_READ_INTERVAL);

    DEBUG_PRINTLN("[Task] Sensor task started.");

    while (1) {
        vTaskDelayUntil(&last_wake, period);

        // 读取压力传感器
        g_hx711.update();

        // 检测按压手势
        PressGesture gesture = g_hx711.getGesture();
        if (gesture != PressGesture::NONE) {
            PressEvent evt = {(int)gesture};
            xQueueSend(g_press_queue, &evt, 0);
        }

        // 压力自适应触觉强度
        float pressure = g_hx711.getPressureNormalized();
        g_haptics.adjustByPressure(pressure);
    }
}

// ============================================================
// 音频处理任务 (Core 1)
// ============================================================
void taskAudioProcess(void* param) {
    TickType_t last_wake = xTaskGetTickCount();
    const TickType_t period = pdMS_TO_TICKS(50);

    DEBUG_PRINTLN("[Task] Audio task started.");

    while (1) {
        vTaskDelayUntil(&last_wake, period);
        g_voice.update();
    }
}

// ============================================================
// 摄像头AI任务 (Core 1)
// ============================================================
void taskCameraAI(void* param) {
    DEBUG_PRINTLN("[Task] Camera AI task started.");

    while (1) {
        // 根据当前状态决定是否运行
        SystemState state = g_state.getState();

        if (state == SystemState::CAMERA_OCR) {
            OCRResult result;
            if (g_ocr.recognizeGeneral(result)) {
                g_ui.showText(result.text);
            }
        } else if (state == SystemState::CAMERA_OBSTACLE) {
            ObstacleResult result;
            if (g_obstacle.detect(result)) {
                g_obstacle.announceObstacle(result);
            }
        }

        vTaskDelay(pdMS_TO_TICKS(500));
    }
}

// ============================================================
// 智能家居通信任务 (Core 1)
// ============================================================
void taskSmartHome(void* param) {
    DEBUG_PRINTLN("[Task] Smart home task started.");

    while (1) {
        g_wifi.update();
        g_device_ctrl.update();
        vTaskDelay(pdMS_TO_TICKS(100));
    }
}

// ============================================================
// 显示UI任务 (Core 1)
// ============================================================
void taskDisplayUI(void* param) {
    TickType_t last_wake = xTaskGetTickCount();
    const TickType_t period = pdMS_TO_TICKS(UI_UPDATE_INTERVAL);

    DEBUG_PRINTLN("[Task] Display UI task started.");

    while (1) {
        vTaskDelayUntil(&last_wake, period);
        g_ui.update();

        // 更新状态栏
        int battery = 85; // 从ADC读取电池电压
        g_ui.updateStatusBar(battery, g_wifi.isWiFiConnected(), nullptr);
    }
}

// ============================================================
// 系统心跳 (LED + 健康检查)
// ============================================================
void taskHeartbeat(void* param) {
    DEBUG_PRINTLN("[Task] Heartbeat task started.");

    while (1) {
        digitalWrite(PIN_LED_RGB, !digitalRead(PIN_LED_RGB));

        // 打印系统状态 (调试)
        DEBUG_PRINTF("[Heartbeat] State: %d, Angle: %.2f, FPS: %.1f\n",
            (int)g_state.getState(),
            g_foc.getAngle(),
            g_encoder.readVelocityRPS());

        vTaskDelay(pdMS_TO_TICKS(HEARTBEAT_INTERVAL));
    }
}

// ============================================================
// 主事件处理 (在 main loop 中运行, Core 1)
// ============================================================
void processEvents() {
    RotationEvent rot;
    while (xQueueReceive(g_rotation_queue, &rot, 0) == pdTRUE) {
        g_state.onKnobRotate(rot.delta_angle, rot.velocity);
    }

    PressEvent press;
    while (xQueueReceive(g_press_queue, &press, 0) == pdTRUE) {
        g_state.onPressGesture(press.gesture);
    }
}

// ============================================================
// 初始化
// ============================================================
void setup() {
    // 基础初始化
    Serial.begin(DEBUG_BAUD);
    delay(500);

    DEBUG_PRINTLN("\n\n============================================");
    DEBUG_PRINTF("  %s v%s\n", FIRMWARE_NAME, FIRMWARE_VERSION);
    DEBUG_PRINTLN("  FOC触感反馈智能旋钮 - 面向视障人士");
    DEBUG_PRINTLN("  基于 ESP32-P4 微控制器");
    DEBUG_PRINTLN("============================================\n");

    // GPIO初始化
    pinMode(PIN_BTN_CENTER, INPUT_PULLUP);
    pinMode(PIN_BTN_AUX1, INPUT_PULLUP);
    pinMode(PIN_BTN_AUX2, INPUT_PULLUP);
    pinMode(PIN_LED_RGB, OUTPUT);
    pinMode(PIN_VIBRATION_MOTOR, OUTPUT);
    digitalWrite(PIN_LED_RGB, HIGH);

    // 初始化振动马达
    ledcSetup(0, 5000, 8);
    ledcAttachPin(PIN_VIBRATION_MOTOR, 0);

    // 创建消息队列
    g_rotation_queue = xQueueCreate(32, sizeof(RotationEvent));
    g_press_queue = xQueueCreate(16, sizeof(PressEvent));
    g_command_queue = xQueueCreate(16, sizeof(int));

    // ---- 按顺序初始化各子系统 ----

    // 1. 传感器
    if (!g_encoder.begin()) {
        DEBUG_PRINTLN("[SETUP] ERROR: Encoder init failed!");
    }

    if (!g_hx711.begin()) {
        DEBUG_PRINTLN("[SETUP] WARNING: HX711 init failed, pressure disabled.");
    }

    // 2. FOC电机控制 (依赖传感器)
    if (!g_foc.begin()) {
        DEBUG_PRINTLN("[SETUP] ERROR: FOC init failed!");
    }

    // 3. 语音芯片
    if (!g_voice.begin()) {
        DEBUG_PRINTLN("[SETUP] WARNING: Voice chip init failed.");
    }

    // 4. 显示屏
    if (!g_ui.begin()) {
        DEBUG_PRINTLN("[SETUP] WARNING: Display init failed.");
    }

    // 5. WiFi/BLE通信
    if (!g_wifi.begin()) {
        DEBUG_PRINTLN("[SETUP] WiFi init failed, running offline.");
    }

    // 设置MQTT消息回调
    g_wifi.setMqttCallback([](const char* topic, const char* payload) {
        g_device_ctrl.onMqttMessage(topic, payload);
    });

    // 6. 智能家居控制器
    if (!g_device_ctrl.begin()) {
        DEBUG_PRINTLN("[SETUP] WARNING: Device controller init failed.");
    }

    // 7. 摄像头 (可选)
    if (g_camera.begin()) {
        g_ocr.begin();
        g_obstacle.begin();
    } else {
        DEBUG_PRINTLN("[SETUP] Camera not available.");
    }

    // 8. 系统状态机
    g_state.begin();

    // ---- 创建 FreeRTOS 任务 ----

    // Core 0: 高频实时任务
    xTaskCreatePinnedToCore(
        taskFOControl, "FOC",
        TASK_STACK_FOC, nullptr,
        TASK_PRIO_FOC, nullptr, 0);

    xTaskCreatePinnedToCore(
        taskSensorRead, "Sensor",
        TASK_STACK_FOC / 2, nullptr,
        TASK_PRIO_FOC - 1, nullptr, 0);

    // Core 1: 应用层任务
    xTaskCreatePinnedToCore(
        taskDisplayUI, "Display",
        TASK_STACK_DISPLAY, nullptr,
        TASK_PRIO_DISPLAY, nullptr, 1);

    xTaskCreatePinnedToCore(
        taskSmartHome, "SmartHome",
        TASK_STACK_SMARTHOME, nullptr,
        TASK_PRIO_SMARTHOME, nullptr, 1);

    xTaskCreatePinnedToCore(
        taskAudioProcess, "Audio",
        TASK_STACK_AUDIO, nullptr,
        TASK_PRIO_AUDIO, nullptr, 1);

    xTaskCreatePinnedToCore(
        taskCameraAI, "CameraAI",
        TASK_STACK_CAMERA, nullptr,
        TASK_PRIO_CAMERA, nullptr, 1);

    xTaskCreatePinnedToCore(
        taskHeartbeat, "Heartbeat",
        2048, nullptr, 0, nullptr, 1);

    // 启动完成
    g_voice.speak(VoiceMessages::BOOT_COMPLETE, VoicePriority::NORMAL);
    DEBUG_PRINTLN("[SETUP] System ready!");

    // 初始校准
    g_foc.calibrateSensor();
    g_foc.enable();
    g_haptics.loadPreset(ApplicationPreset::FREEMODE);
}

// ============================================================
// 主循环 (Core 1 - 低优先级事件处理)
// ============================================================
void loop() {
    // 处理各子系统事件
    processEvents();

    // 检查物理按键 (轮询)
    static uint32_t last_btn_check = 0;
    if (millis() - last_btn_check > 20) {
        last_btn_check = millis();

        // 中心按键
        static bool btn_center_prev = true;
        bool btn_center = digitalRead(PIN_BTN_CENTER);
        if (btn_center_prev && !btn_center) {
            // 按下
            g_hx711.tare(); // 临时: 按键也触发功能
            PressEvent evt = {0}; // SHORT_PRESS
            xQueueSend(g_press_queue, &evt, 0);
        }
        btn_center_prev = btn_center;

        // 辅助按键
        static bool btn_aux1_prev = true, btn_aux2_prev = true;
        bool btn_aux1 = digitalRead(PIN_BTN_AUX1);
        bool btn_aux2 = digitalRead(PIN_BTN_AUX2);

        if (btn_aux1_prev && !btn_aux1) {
            g_state.onAuxButton(0, false);
        }
        if (btn_aux2_prev && !btn_aux2) {
            g_state.onAuxButton(1, false);
        }
        btn_aux1_prev = btn_aux1;
        btn_aux2_prev = btn_aux2;
    }

    // 长按检测
    static uint32_t btn_press_start = 0;
    if (digitalRead(PIN_BTN_CENTER) == LOW) {
        if (btn_press_start == 0) {
            btn_press_start = millis();
        } else if (millis() - btn_press_start > 3000) {
            // 3秒长按 → 紧急模式
            g_state.transitionTo(SystemState::EMERGENCY);
            btn_press_start = 0;
        }
    } else {
        btn_press_start = 0;
    }

    delay(1);
}

// ============================================================
// MQTT 回调 (由 WiFiManager 的任务上下文调用)
// ============================================================
void mqttCallback(char* topic, byte* payload, unsigned int length) {
    char msg[256];
    unsigned int len = min(length, (unsigned int)255);
    memcpy(msg, payload, len);
    msg[len] = '\0';
    g_device_ctrl.onMqttMessage(topic, msg);
}
