/**
 * @file haptic_effects.h
 * @brief 可编程触觉效果库
 *
 * 提供丰富的触觉反馈效果配置，支持运行时动态切换：
 * - 连续旋转 (无触觉)
 * - 有级旋转 (可配置档位数和强度)
 * - 阻尼旋转 (粘滞感)
 * - 限位旋转 (角度范围限制)
 * - 弹簧回弹 (自动回中)
 * - 震动反馈 (多模式)
 * - 自定义效果 (通过API调整)
 */

#ifndef HAPTIC_EFFECTS_H
#define HAPTIC_EFFECTS_H

#include <Arduino.h>
#include "foc_controller.h"

// ============================================================
// 预设触觉效果配置
// ============================================================
struct DetentConfig {
    int count = 12;             // 档位数
    float strength = 0.3f;      // 强度 (0~1)
    float deadband = 0.05f;     // 死区宽度 (相对档位间距)
};

struct DampingConfig {
    float strength = 0.15f;     // 阻尼系数
    float static_friction = 0.02f; // 静摩擦力 (启动阻力)
};

struct LimitConfig {
    float min_angle = -PI;      // 最小角度 (rad)
    float max_angle = PI;       // 最大角度 (rad)
    float strength = 0.8f;      // 限位力度
    float softness = 0.1f;      // 软限位过渡区 (rad)
};

struct VibrationConfig {
    enum Pattern {
        CONSTANT = 0,           // 持续震动
        PULSE,                  // 脉冲式
        RAMP_UP,                // 渐强
        RAMP_DOWN,              // 渐弱
        BUZZ,                   // 短蜂鸣
        PATTERN_SOS,            // 三短三长三短
        PATTERN_HEARTBEAT,      // 心跳
    };
    Pattern pattern = CONSTANT;
    float intensity = 0.4f;
    float frequency = 80.0f;    // Hz
    uint32_t duration = 500;    // ms
};

// ============================================================
// 应用场景预设
// ============================================================
enum class ApplicationPreset {
    VOLUME_CONTROL,     // 音量控制 (光滑 + 档位)
    TEMPERATURE_SET,    // 温度设置 (16-32°C, 有级, 限位)
    LIGHT_DIMMER,       // 灯光亮度 (0-100%, 连续)
    MENU_NAVIGATION,    // 菜单导航 (档位 + 边界限位)
    MEDIA_SEEK,         // 媒体快进/快退 (阻尼)
    ZOOM_CONTROL,       // 缩放控制 (精细档位)
    EMERGENCY,          // 紧急模式 (强烈震动)
    FREEMODE,           // 自由模式 (零阻尼)
};

// ============================================================
// HapticEffects 管理器
// ============================================================
class HapticEffects {
public:
    HapticEffects(FOCController& foc) : foc_(foc) {}

    /**
     * @brief 加载应用预设
     */
    void loadPreset(ApplicationPreset preset);

    /**
     * @brief 配置档位效果
     */
    void configureDetents(const DetentConfig& config);

    /**
     * @brief 配置阻尼效果
     */
    void configureDamping(const DampingConfig& config);

    /**
     * @brief 配置限位效果
     */
    void configureLimits(const LimitConfig& config);

    /**
     * @brief 触发震动效果
     */
    void playVibration(const VibrationConfig& config);

    /**
     * @brief 停止所有触觉效果
     */
    void stopAll();

    /**
     * @brief 更新触觉状态 (需在主循环中调用)
     */
    void update();

    // ----- 动态调整 -----
    /** @brief 动态调整档位强度 (用于旋钮按压力度感应) */
    void adjustByPressure(float pressure_normalized);

    /** @brief 动态调整档位数量 (运行时) */
    void setLiveDetentCount(int count);

private:
    FOCController& foc_;
    ApplicationPreset current_preset_ = ApplicationPreset::FREEMODE;

    DetentConfig detent_cfg_;
    DampingConfig damping_cfg_;
    LimitConfig limit_cfg_;
    VibrationConfig vibration_cfg_;

    bool vibration_playing_ = false;
    uint32_t vibration_start_ = 0;

    float computePatternIntensity(const VibrationConfig& cfg, uint32_t elapsed);
};

#endif // HAPTIC_EFFECTS_H
