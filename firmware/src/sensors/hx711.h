/**
 * @file hx711.h
 * @brief HX711 24-bit ADC 压力传感器驱动
 *
 * HX711 是一款专为高精度电子秤设计的24位A/D转换器芯片。
 * 本项目使用4个应变片组成惠斯通电桥，检测旋钮按压压力。
 * 压力检测用于:
 *   - 按压确认反馈 (通过FOC震动模拟按键触感)
 *   - 按压力度感知 (调节触觉强度)
 *   - 手势识别 (长按/短按/双击)
 */

#ifndef HX711_SENSOR_H
#define HX711_SENSOR_H

#include <Arduino.h>

// ============================================================
// 按压状态定义
// ============================================================
enum class PressState {
    RELEASED = 0,       // 释放
    TOUCHING,           // 轻触 (压力 > 触摸阈值)
    PRESSING,           // 按压 (压力 > 按压阈值)
    PRESSED_HARD,       // 重压 (压力 > 重压阈值)
};

enum class PressGesture {
    NONE = 0,
    SHORT_PRESS,        // 短按 (< 500ms)
    LONG_PRESS,         // 长按 (> 800ms)
    DOUBLE_PRESS,       // 双击
    HOLD,               // 持续按住
};

// ============================================================
// HX711 驱动类
// ============================================================
class HX711 {
public:
    HX711(int sck_pin, int dout_pin, uint8_t gain = 128);

    /**
     * @brief 初始化HX711
     * @return 是否成功
     */
    bool begin();

    /**
     * @brief 读取原始ADC值 (24-bit)
     * @return 原始值 (有符号, 补码)
     */
    int32_t readRaw();

    /**
     * @brief 读取滤波后的平均值
     * @param samples 采样次数 (1~64)
     */
    int32_t readAverage(int samples = 8);

    /**
     * @brief 去皮 (将当前读数设为零点)
     */
    void tare();

    /**
     * @brief 设置去皮值
     */
    void setTareOffset(int32_t offset);

    /**
     * @brief 获取去皮后的读数
     */
    int32_t getValue();

    /**
     * @brief 获取归一化压力值 (0.0~1.0)
     * @param max_raw 最大ADC值 (校准获得)
     */
    float getPressureNormalized(int32_t max_raw = 100000);

    /**
     * @brief 更新按压状态 (需在主循环中高频调用)
     */
    void update();

    /**
     * @brief 获取当前按压状态
     */
    PressState getPressState() const { return press_state_; }

    /**
     * @brief 检测按压手势
     * @return 检测到的手势 (消费后返回NONE)
     */
    PressGesture getGesture();

    /**
     * @brief 是否正在被按压
     */
    bool isPressed() const { return press_state_ >= PressState::PRESSING; }

    /**
     * @brief 获取按压持续时间 (ms)
     */
    uint32_t getPressDuration() const;

    /**
     * @brief 设置压力阈值
     */
    void setThresholds(int32_t touch, int32_t press, int32_t hard);

    /**
     * @brief 校准 (测量零点漂移)
     */
    void calibrate(int samples = 64);

private:
    int sck_pin_;
    int dout_pin_;
    uint8_t gain_;

    int32_t tare_offset_;
    int32_t current_value_;
    float pressure_normalized_;

    PressState press_state_;
    PressGesture last_gesture_;
    bool gesture_consumed_;

    uint32_t press_start_ms_;
    uint32_t release_start_ms_;
    uint32_t last_press_time_;

    int32_t threshold_touch_;
    int32_t threshold_press_;
    int32_t threshold_hard_;

    /**
     * @brief 等待HX711转换完成
     * @return 是否成功 (超时返回false)
     */
    bool waitReady(uint32_t timeout_ms = 100);

    /**
     * @brief 读取一个24-bit样本
     */
    bool readSample(int32_t* value);

    /**
     * @brief 检测手势状态机
     */
    PressGesture detectGesture();
};

#endif // HX711_SENSOR_H
