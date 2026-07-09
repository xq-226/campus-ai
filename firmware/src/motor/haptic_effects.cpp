/**
 * @file haptic_effects.cpp
 * @brief 触觉效果库实现
 */

#include "haptic_effects.h"

void HapticEffects::loadPreset(ApplicationPreset preset) {
    current_preset_ = preset;
    vibration_playing_ = false;
    foc_.setHapticConfig(HapticConfig::NONE);
    foc_.setAngleLimits(-100, 100); // 清除限位

    switch (preset) {
        case ApplicationPreset::VOLUME_CONTROL:
            // 音量0-100, 有档位但不限位
            detent_cfg_ = {10, 0.25f, 0.04f};
            damping_cfg_ = {0.05f, 0.01f};
            configureDetents(detent_cfg_);
            configureDamping(damping_cfg_);
            foc_.setHapticConfig(HapticConfig::DETENTS);
            break;

        case ApplicationPreset::TEMPERATURE_SET:
            // 16-32°C, 有级+限位
            detent_cfg_ = {16, 0.35f, 0.06f};
            configureDetents(detent_cfg_);
            limit_cfg_ = {-PI, PI, 0.9f, 0.15f};
            configureLimits(limit_cfg_);
            foc_.setHapticConfig(HapticConfig::DETENTS);
            break;

        case ApplicationPreset::LIGHT_DIMMER:
            // 灯光亮度, 平滑无级
            damping_cfg_ = {0.1f, 0.02f};
            configureDamping(damping_cfg_);
            foc_.setHapticConfig(HapticConfig::DAMPING);
            break;

        case ApplicationPreset::MENU_NAVIGATION:
            // 菜单导航: 大档位 + 边界限位
            detent_cfg_ = {4, 0.4f, 0.08f};
            configureDetents(detent_cfg_);
            limit_cfg_ = {-PI * 0.8f, PI * 0.8f, 0.7f, 0.12f};
            configureLimits(limit_cfg_);
            foc_.setHapticConfig(HapticConfig::DETENTS);
            break;

        case ApplicationPreset::MEDIA_SEEK:
            // 媒体控制: 阻尼为主, 轻档位
            damping_cfg_ = {0.2f, 0.03f};
            detent_cfg_ = {30, 0.08f, 0.02f};
            configureDamping(damping_cfg_);
            configureDetents(detent_cfg_);
            foc_.setHapticConfig(HapticConfig::DAMPING);
            break;

        case ApplicationPreset::ZOOM_CONTROL:
            // 缩放控制: 精细档位
            detent_cfg_ = {50, 0.15f, 0.03f};
            configureDetents(detent_cfg_);
            foc_.setHapticConfig(HapticConfig::DETENTS);
            break;

        case ApplicationPreset::EMERGENCY:
            // 紧急模式: 强烈连续震动
            stopAll();
            vibration_cfg_ = {VibrationConfig::PATTERN_SOS, 1.0f, 80.0f, 5000};
            playVibration(vibration_cfg_);
            break;

        case ApplicationPreset::FREEMODE:
        default:
            // 自由旋转
            stopAll();
            break;
    }

    DEBUG_PRINTF("[Haptic] Preset loaded: %d\n", (int)preset);
}

void HapticEffects::configureDetents(const DetentConfig& config) {
    detent_cfg_ = config;
    foc_.setDetentCount(config.count);
    foc_.setDetentStrength(config.strength);
}

void HapticEffects::configureDamping(const DampingConfig& config) {
    damping_cfg_ = config;
    foc_.setDampingStrength(config.strength);
}

void HapticEffects::configureLimits(const LimitConfig& config) {
    limit_cfg_ = config;
    foc_.setAngleLimits(config.min_angle, config.max_angle);
}

void HapticEffects::playVibration(const VibrationConfig& config) {
    vibration_cfg_ = config;
    vibration_start_ = millis();
    vibration_playing_ = true;

    switch (config.pattern) {
        case VibrationConfig::CONSTANT:
            foc_.triggerVibration(config.intensity, config.duration);
            break;
        case VibrationConfig::PULSE:
            // 周期性脉冲在update()中处理
            foc_.triggerVibration(config.intensity, 100);
            break;
        case VibrationConfig::BUZZ:
            foc_.triggerVibration(config.intensity, 200);
            break;
        default:
            foc_.triggerVibration(config.intensity, config.duration);
            break;
    }
}

void HapticEffects::stopAll() {
    vibration_playing_ = false;
    foc_.setHapticConfig(HapticConfig::NONE);
    foc_.triggerVibration(0, 0);
}

void HapticEffects::update() {
    if (!vibration_playing_) return;

    uint32_t elapsed = millis() - vibration_start_;

    if (elapsed >= vibration_cfg_.duration) {
        vibration_playing_ = false;
        foc_.triggerVibration(0, 0);
        return;
    }

    // 处理复杂震动模式
    float intensity = computePatternIntensity(vibration_cfg_, elapsed);

    if (vibration_cfg_.pattern == VibrationConfig::PULSE) {
        // 脉冲模式: 每200ms一个脉冲
        uint32_t phase = elapsed % 400;
        if (phase < 100) {
            foc_.triggerVibration(intensity, 150);
        }
    } else if (vibration_cfg_.pattern == VibrationConfig::RAMP_UP) {
        // 渐强
        float progress = (float)elapsed / vibration_cfg_.duration;
        foc_.triggerVibration(intensity * progress, 50);
    } else if (vibration_cfg_.pattern == VibrationConfig::RAMP_DOWN) {
        // 渐弱
        float progress = 1.0f - (float)elapsed / vibration_cfg_.duration;
        foc_.triggerVibration(intensity * progress, 50);
    }
}

float HapticEffects::computePatternIntensity(const VibrationConfig& cfg, uint32_t elapsed) {
    float t = (float)elapsed / max((uint32_t)1, cfg.duration);

    switch (cfg.pattern) {
        case VibrationConfig::CONSTANT:
            return cfg.intensity;

        case VibrationConfig::RAMP_UP:
            return cfg.intensity * t;

        case VibrationConfig::RAMP_DOWN:
            return cfg.intensity * (1.0f - t);

        case VibrationConfig::PATTERN_SOS: {
            // SOS 模式: ...---...
            // 短: 100ms on/100ms off, 长: 300ms on/100ms off
            uint32_t cycle = elapsed % 2000; // 2秒周期
            if (cycle < 600) {
                // 三短
                uint32_t s = cycle % 200;
                return (s < 100) ? cfg.intensity : 0;
            } else if (cycle < 1400) {
                // 三长
                uint32_t s = (cycle - 600) % 400;
                return (s < 300) ? cfg.intensity : 0;
            } else {
                // 再三短
                uint32_t s = (cycle - 1400) % 200;
                return (s < 100) ? cfg.intensity : 0;
            }
        }

        case VibrationConfig::PATTERN_HEARTBEAT: {
            // 心跳模式: bum-bum ... bum-bum ...
            uint32_t cycle = elapsed % 1500;
            if (cycle < 100) return cfg.intensity;
            if (cycle >= 200 && cycle < 300) return cfg.intensity;
            return 0;
        }

        case VibrationConfig::PULSE:
        case VibrationConfig::BUZZ:
        default:
            return cfg.intensity;
    }
}

void HapticEffects::adjustByPressure(float pressure_normalized) {
    // 压力越大 -> 触觉反馈越强 (帮助视障用户感知力度)
    float adjusted = constrain(pressure_normalized, 0.0f, 1.0f);
    foc_.setDetentStrength(HAPTIC_DETENT_STRENGTH + adjusted * 0.3f);
}

void HapticEffects::setLiveDetentCount(int count) {
    detent_cfg_.count = count;
    foc_.setDetentCount(count);
}
