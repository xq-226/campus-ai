/**
 * @file state_machine.cpp
 * @brief 系统状态机实现
 */

#include "state_machine.h"
#include "../../include/config.h"
#include "../motor/foc_controller.h"
#include "../motor/haptic_effects.h"
#include "../audio/cx800_voice.h"
#include "../smart_home/device_control.h"
#include "../display/ui_manager.h"

StateMachine g_state;

StateMachine::StateMachine()
    : current_state_(SystemState::BOOTING)
    , previous_state_(SystemState::BOOTING)
    , control_target_(ControlTarget::NONE)
    , detent_position_(0)
    , detent_total_(12)
    , accumulated_angle_(0)
    , state_entry_ms_(0)
{
}

void StateMachine::begin() {
    DEBUG_PRINTLN("[State] State machine initialized.");
    transitionTo(SystemState::IDLE);
}

void StateMachine::transitionTo(SystemState new_state) {
    if (new_state == current_state_) return;

    onExitState(current_state_);
    previous_state_ = current_state_;
    current_state_ = new_state;
    state_entry_ms_ = millis();
    onEnterState(new_state);

    DEBUG_PRINTF("[State] %d -> %d\n", (int)previous_state_, (int)current_state_);
}

void StateMachine::onEnterState(SystemState state) {
    switch (state) {
        case SystemState::BOOTING:
            break;

        case SystemState::IDLE:
            g_ui.switchPage(UIPage::HOME);
            g_foc.setHapticConfig(HapticConfig::DAMPING);
            g_foc.setDampingStrength(0.05f);  // 轻阻尼
            detent_total_ = 0;
            detent_position_ = 0;
            break;

        case SystemState::DEVICE_CONTROL:
            g_ui.switchPage(UIPage::DEVICE_CONTROL);
            // 设备列表: 4档 (灯光/空调/电视/音乐)
            detent_total_ = 4;
            g_foc.setHapticConfig(HapticConfig::DETENTS);
            g_foc.setDetentCount(4);
            g_foc.setDetentStrength(0.35f);
            g_voice.speak("设备控制模式", VoicePriority::NORMAL);
            g_voice.announceDetentPosition(0, 4);
            break;

        case SystemState::LIGHT_CONTROL:
            control_target_ = ControlTarget::LIGHT_BRIGHTNESS;
            g_foc.setHapticConfig(HapticConfig::DAMPING);
            g_foc.setDampingStrength(0.1f);
            g_voice.speak("灯光亮度调节", VoicePriority::NORMAL);
            break;

        case SystemState::AC_CONTROL:
            control_target_ = ControlTarget::AC_TEMPERATURE;
            detent_total_ = 16; // 16~32°C, 每度一档
            g_foc.setHapticConfig(HapticConfig::DETENTS);
            g_foc.setDetentCount(16);
            g_foc.setDetentStrength(0.3f);
            g_voice.speak("空调温度调节", VoicePriority::NORMAL);
            break;

        case SystemState::TV_CONTROL:
            control_target_ = ControlTarget::TV_VOLUME;
            g_foc.setHapticConfig(HapticConfig::DAMPING);
            g_foc.setDampingStrength(0.15f);
            g_voice.speak("电视音量调节", VoicePriority::NORMAL);
            break;

        case SystemState::MUSIC_PLAYER:
            g_ui.switchPage(UIPage::MUSIC_PLAYER);
            detent_total_ = 3; // 播放/暂停 | 上一首 | 下一首
            g_foc.setHapticConfig(HapticConfig::DETENTS);
            g_foc.setDetentCount(3);
            g_voice.speak("音乐播放器", VoicePriority::NORMAL);
            break;

        case SystemState::CAMERA_OCR:
            g_ui.switchPage(UIPage::CAMERA_VIEW);
            g_foc.setHapticConfig(HapticConfig::DAMPING);
            g_voice.speak("文字识别模式，请对准文字", VoicePriority::HIGH);
            break;

        case SystemState::CAMERA_OBSTACLE:
            g_voice.speak("障碍物检测模式已启动", VoicePriority::HIGH);
            g_foc.setHapticConfig(HapticConfig::DAMPING);
            break;

        case SystemState::PHONE_CALL:
            g_voice.speak("通话中", VoicePriority::HIGH);
            g_foc.setHapticConfig(HapticConfig::NONE);
            break;

        case SystemState::SETTINGS:
            g_ui.switchPage(UIPage::SETTINGS);
            detent_total_ = 5;
            g_foc.setHapticConfig(HapticConfig::DETENTS);
            g_foc.setDetentCount(5);
            g_voice.speak("设置菜单", VoicePriority::NORMAL);
            break;

        case SystemState::EMERGENCY:
            g_ui.switchPage(UIPage::EMERGENCY);
            g_foc.triggerVibration(1.0f, 500);
            g_device_ctrl.sceneEmergency();
            g_voice.speak("紧急模式", VoicePriority::EMERGENCY);
            break;

        case SystemState::SLEEP:
            g_foc.disable();
            g_ui.setBrightness(0);
            break;
    }
}

void StateMachine::onExitState(SystemState state) {
    accumulated_angle_ = 0;
    detent_position_ = 0;
    // 清理特定状态的资源
    switch (state) {
        default: break;
    }
}

void StateMachine::onKnobRotate(float delta_angle, float velocity) {
    accumulated_angle_ += delta_angle;

    switch (current_state_) {
        case SystemState::IDLE: {
            // 在待机状态，旋转切换控制目标
            float detent_angle = TWO_PI / 6; // 6个快捷模式
            int new_pos = round(fmod(abs(accumulated_angle_), TWO_PI) / detent_angle) % 6;
            if (new_pos != detent_position_) {
                detent_position_ = new_pos;
                // 旋到对应模式时语音提示
                const char* modes[] = {"主页", "灯光", "空调", "电视", "音乐", "设置"};
                if (new_pos < 6) {
                    g_voice.speak(modes[new_pos], VoicePriority::LOW);
                }
            }
            break;
        }

        case SystemState::DEVICE_CONTROL:
            handleRotationForState(delta_angle, velocity);
            break;

        case SystemState::LIGHT_CONTROL:
            // 连续调节亮度
            if (fabs(accumulated_angle_) > 0.02f) {
                int delta = (accumulated_angle_ > 0) ? 1 : -1;
                accumulated_angle_ = 0;
                updateControlValue(delta);
            }
            break;

        case SystemState::AC_CONTROL:
        case SystemState::TV_CONTROL:
        case SystemState::MUSIC_PLAYER:
            handleRotationForState(delta_angle, velocity);
            break;

        case SystemState::SETTINGS:
            handleRotationForState(delta_angle, velocity);
            break;

        default:
            break;
    }
}

void StateMachine::handleRotationForState(float delta_angle, float velocity) {
    float detent_angle = TWO_PI / max(1, detent_total_);
    int new_pos = detent_position_;

    if (accumulated_angle_ > detent_angle) {
        new_pos = (detent_position_ + 1) % detent_total_;
        accumulated_angle_ -= detent_angle;
    } else if (accumulated_angle_ < -detent_angle) {
        new_pos = (detent_position_ - 1 + detent_total_) % detent_total_;
        accumulated_angle_ += detent_angle;
    }

    if (new_pos != detent_position_) {
        int old_pos = detent_position_;
        detent_position_ = new_pos;
        updateControlValue(new_pos > old_pos ? 1 : -1);
    }

    (void)velocity;
}

void StateMachine::updateControlValue(int direction) {
    switch (control_target_) {
        case ControlTarget::LIGHT_BRIGHTNESS:
            g_device_ctrl.lightSetBrightness(0,
                constrain(detent_position_ * 10, 0, 100));
            g_voice.speakf(VoicePriority::LOW, "亮度 %d", detent_position_ * 10);
            break;
        case ControlTarget::AC_TEMPERATURE:
            g_device_ctrl.acSetTemperature(0,
                16.0f + detent_position_);
            break;
        case ControlTarget::TV_VOLUME:
            g_device_ctrl.tvAdjustVolume(0, direction * 5);
            break;
        case ControlTarget::MUSIC_VOLUME:
            g_device_ctrl.musicSetVolume(0,
                constrain(detent_position_ * 5, 0, 100));
            break;
        default:
            break;
    }
}

void StateMachine::onPressGesture(int gesture) {
    switch (gesture) {
        case 0: // SHORT_PRESS
            switch (current_state_) {
                case SystemState::IDLE:
                    // 根据当前旋钮位置进入对应模式
                    switch (detent_position_) {
                        case 0: break; // 主页, 不变
                        case 1: transitionTo(SystemState::LIGHT_CONTROL); break;
                        case 2: transitionTo(SystemState::AC_CONTROL); break;
                        case 3: transitionTo(SystemState::TV_CONTROL); break;
                        case 4: transitionTo(SystemState::MUSIC_PLAYER); break;
                        case 5: transitionTo(SystemState::SETTINGS); break;
                    }
                    break;
                case SystemState::DEVICE_CONTROL:
                    // 确认选择当前设备
                    g_device_ctrl.togglePower(detent_position_);
                    break;
                case SystemState::LIGHT_CONTROL:
                    g_device_ctrl.lightToggle(0);
                    break;
                case SystemState::AC_CONTROL:
                case SystemState::TV_CONTROL:
                    // 短按返回设备列表
                    transitionTo(SystemState::DEVICE_CONTROL);
                    break;
                case SystemState::MUSIC_PLAYER:
                    g_device_ctrl.musicTogglePlayPause(0);
                    break;
                default:
                    break;
            }
            break;

        case 1: // LONG_PRESS
            // 长按: 语音命令模式或返回主页
            if (current_state_ != SystemState::IDLE) {
                transitionTo(SystemState::IDLE);
            } else {
                g_voice.speak("请说出指令", VoicePriority::NORMAL);
            }
            break;

        case 2: // DOUBLE_PRESS
            // 双击: 紧急模式
            transitionTo(SystemState::EMERGENCY);
            break;

        default:
            break;
    }
}

void StateMachine::onAuxButton(int button_id, bool long_press) {
    if (button_id == 0) {
        // 辅助键1: 切换摄像头模式
        if (long_press) {
            transitionTo(SystemState::CAMERA_OBSTACLE);
        } else {
            transitionTo(SystemState::CAMERA_OCR);
        }
    } else if (button_id == 1) {
        // 辅助键2: 返回主页
        transitionTo(SystemState::IDLE);
    }
}

void StateMachine::onVoiceCommand(const char* command) {
    String cmd(command);
    cmd.toLowerCase();

    if (cmd.indexOf("开灯") >= 0) {
        g_device_ctrl.lightPowerOn(0);
    } else if (cmd.indexOf("关灯") >= 0) {
        g_device_ctrl.lightPowerOff(0);
    } else if (cmd.indexOf("开空调") >= 0) {
        transitionTo(SystemState::AC_CONTROL);
        g_device_ctrl.acPowerOn(0);
    } else if (cmd.indexOf("关空调") >= 0) {
        g_device_ctrl.acPowerOff(0);
    } else if (cmd.indexOf("温度") >= 0) {
        transitionTo(SystemState::AC_CONTROL);
    } else if (cmd.indexOf("播放音乐") >= 0) {
        transitionTo(SystemState::MUSIC_PLAYER);
        g_device_ctrl.musicPlay(0);
    } else if (cmd.indexOf("紧急") >= 0 || cmd.indexOf("救命") >= 0) {
        transitionTo(SystemState::EMERGENCY);
    } else if (cmd.indexOf("回家") >= 0) {
        g_device_ctrl.sceneArriveHome();
    } else if (cmd.indexOf("离家") >= 0) {
        g_device_ctrl.sceneLeaveHome();
    } else if (cmd.indexOf("识别") >= 0) {
        transitionTo(SystemState::CAMERA_OCR);
    } else if (cmd.indexOf("导航") >= 0) {
        transitionTo(SystemState::CAMERA_OBSTACLE);
    } else if (cmd.indexOf("主页") >= 0 || cmd.indexOf("返回") >= 0) {
        transitionTo(SystemState::IDLE);
    }
}

void StateMachine::update() {
    // 超时自动返回IDLE (5分钟无操作)
    if (current_state_ != SystemState::IDLE &&
        current_state_ != SystemState::EMERGENCY &&
        current_state_ != SystemState::CAMERA_OBSTACLE) {
        uint32_t elapsed = millis() - state_entry_ms_;
        if (elapsed > 300000) { // 5分钟
            transitionTo(SystemState::IDLE);
        }
    }
}
