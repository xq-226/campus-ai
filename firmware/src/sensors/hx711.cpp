/**
 * @file hx711.cpp
 * @brief HX711 压力传感器驱动实现
 */

#include "hx711.h"
#include "../../include/config.h"

HX711::HX711(int sck_pin, int dout_pin, uint8_t gain)
    : sck_pin_(sck_pin)
    , dout_pin_(dout_pin)
    , gain_(gain)
    , tare_offset_(0)
    , current_value_(0)
    , pressure_normalized_(0)
    , press_state_(PressState::RELEASED)
    , last_gesture_(PressGesture::NONE)
    , gesture_consumed_(true)
    , press_start_ms_(0)
    , release_start_ms_(0)
    , last_press_time_(0)
    , threshold_touch_(1000)     // 默认触摸阈值
    , threshold_press_(5000)     // 默认按压阈值
    , threshold_hard_(30000)     // 默认重压阈值
{
}

bool HX711::begin() {
    DEBUG_PRINTLN("[HX711] Initializing...");

    pinMode(sck_pin_, OUTPUT);
    pinMode(dout_pin_, INPUT);

    digitalWrite(sck_pin_, LOW);

    // 等待芯片就绪
    if (!waitReady(200)) {
        DEBUG_PRINTLN("[HX711] ERROR: Not ready after power-up!");
        return false;
    }

    // 校准零点
    calibrate(32);

    DEBUG_PRINTLN("[HX711] Initialized successfully.");
    return true;
}

bool HX711::waitReady(uint32_t timeout_ms) {
    uint32_t start = millis();
    while (digitalRead(dout_pin_) == HIGH) {
        if (millis() - start > timeout_ms) {
            return false;
        }
        delayMicroseconds(10);
    }
    return true;
}

bool HX711::readSample(int32_t* value) {
    if (!waitReady(100)) {
        return false;
    }

    // 读取24位数据 (MSB first)
    uint32_t data = 0;
    for (int i = 0; i < 24; i++) {
        digitalWrite(sck_pin_, HIGH);
        delayMicroseconds(1);
        data = (data << 1) | digitalRead(dout_pin_);
        digitalWrite(sck_pin_, LOW);
        delayMicroseconds(1);
    }

    // 发送增益选择脉冲 (1~3个脉冲)
    for (int i = 0; i < gain_ / 64; i++) {
        digitalWrite(sck_pin_, HIGH);
        delayMicroseconds(1);
        digitalWrite(sck_pin_, LOW);
        delayMicroseconds(1);
    }

    // 24-bit 补码转32-bit有符号
    if (data & 0x800000) {
        data |= 0xFF000000; // 符号扩展
    }
    *value = (int32_t)data;
    return true;
}

int32_t HX711::readRaw() {
    int32_t value = 0;
    if (readSample(&value)) {
        return value;
    }
    return current_value_; // 读取失败返回上次值
}

int32_t HX711::readAverage(int samples) {
    int64_t sum = 0;
    int valid = 0;
    samples = constrain(samples, 1, 64);

    for (int i = 0; i < samples; i++) {
        int32_t val;
        if (readSample(&val)) {
            sum += val;
            valid++;
        }
    }

    if (valid == 0) return current_value_;
    return (int32_t)(sum / valid);
}

void HX711::tare() {
    tare_offset_ = readAverage(16);
    DEBUG_PRINTF("[HX711] Tare offset: %ld\n", tare_offset_);
}

void HX711::setTareOffset(int32_t offset) {
    tare_offset_ = offset;
}

int32_t HX711::getValue() {
    current_value_ = readAverage(4) - tare_offset_;
    return current_value_;
}

float HX711::getPressureNormalized(int32_t max_raw) {
    getValue();
    if (current_value_ <= 0) return 0;
    if (max_raw <= 0) max_raw = 100000;
    pressure_normalized_ = constrain((float)current_value_ / max_raw, 0.0f, 1.0f);
    return pressure_normalized_;
}

void HX711::calibrate(int samples) {
    DEBUG_PRINTF("[HX711] Calibrating with %d samples...\n", samples);

    // 读取多次取平均值作为零点
    tare_offset_ = readAverage(samples);

    DEBUG_PRINTF("[HX711] Zero offset: %ld\n", tare_offset_);
}

void HX711::update() {
    getValue();
    getPressureNormalized();

    uint32_t now = millis();
    PressState prev_state = press_state_;

    // 判定当前状态
    if (current_value_ > threshold_hard_) {
        press_state_ = PressState::PRESSED_HARD;
    } else if (current_value_ > threshold_press_) {
        press_state_ = PressState::PRESSING;
    } else if (current_value_ > threshold_touch_) {
        press_state_ = PressState::TOUCHING;
    } else {
        press_state_ = PressState::RELEASED;
    }

    // 状态转换跟踪
    if (prev_state == PressState::RELEASED && press_state_ >= PressState::PRESSING) {
        // 开始按压
        press_start_ms_ = now;
    }

    if (prev_state >= PressState::PRESSING && press_state_ == PressState::RELEASED) {
        // 释放
        uint32_t duration = now - press_start_ms_;
        release_start_ms_ = now;
        last_press_time_ = now;

        // 手势检测
        if (duration < 500) {
            // 检查是否是双击
            if (now - last_press_time_ < 400 && last_press_time_ > 0) {
                last_gesture_ = PressGesture::DOUBLE_PRESS;
            } else {
                last_gesture_ = PressGesture::SHORT_PRESS;
            }
        } else if (duration > 800) {
            last_gesture_ = PressGesture::LONG_PRESS;
        }
        gesture_consumed_ = false;
    }
}

PressGesture HX711::getGesture() {
    if (gesture_consumed_) return PressGesture::NONE;
    gesture_consumed_ = true;
    PressGesture g = last_gesture_;
    last_gesture_ = PressGesture::NONE;
    return g;
}

uint32_t HX711::getPressDuration() const {
    if (press_state_ >= PressState::PRESSING) {
        return millis() - press_start_ms_;
    }
    return 0;
}

void HX711::setThresholds(int32_t touch, int32_t press, int32_t hard) {
    threshold_touch_ = touch;
    threshold_press_ = press;
    threshold_hard_ = hard;
}
