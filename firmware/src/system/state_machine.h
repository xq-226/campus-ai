/**
 * @file state_machine.h
 * @brief 系统状态机 - 管理设备工作模式和应用状态
 *
 * 状态转换:
 *   IDLE → [旋转/按压] → DEVICE_CONTROL / MUSIC / CAMERA / SETTINGS
 *   ANY_STATE → [长按3秒] → EMERGENCY
 *   ANY_STATE → [双击] → HOME
 */

#ifndef STATE_MACHINE_H
#define STATE_MACHINE_H

#include <Arduino.h>

// ============================================================
// 系统状态
// ============================================================
enum class SystemState {
    BOOTING = 0,        // 启动中
    IDLE,               // 待机 (显示主页)
    DEVICE_CONTROL,     // 设备控制模式
    LIGHT_CONTROL,      // 灯光控制子模式
    AC_CONTROL,         // 空调控制子模式
    TV_CONTROL,         // 电视控制子模式
    MUSIC_PLAYER,       // 音乐播放器
    CAMERA_OCR,         // 摄像头-文字识别
    CAMERA_OBSTACLE,    // 摄像头-障碍检测
    PHONE_CALL,         // 手机通话
    SETTINGS,           // 设置
    EMERGENCY,          // 紧急模式
    SLEEP,              // 休眠
};

// ============================================================
// 控制目标 (当前旋钮控制的对象)
// ============================================================
enum class ControlTarget {
    NONE = 0,
    LIGHT_BRIGHTNESS,       // 灯光亮度
    LIGHT_COLOR_TEMP,       // 灯光色温
    AC_TEMPERATURE,         // 空调温度
    AC_FAN_SPEED,           // 空调风速
    TV_VOLUME,              // 电视音量
    TV_CHANNEL,             // 电视频道
    MUSIC_VOLUME,           // 音乐音量
    MUSIC_TRACK,            // 音乐曲目
    MENU_NAVIGATION,        // 菜单导航
};

// ============================================================
// 状态机类
// ============================================================
class StateMachine {
public:
    StateMachine();

    /**
     * @brief 初始化状态机
     */
    void begin();

    /**
     * @brief 获取当前状态
     */
    SystemState getState() const { return current_state_; }

    /**
     * @brief 获取控制目标
     */
    ControlTarget getControlTarget() const { return control_target_; }

    /**
     * @brief 状态转换
     */
    void transitionTo(SystemState new_state);

    /**
     * @brief 处理旋钮旋转事件
     * @param delta_angle 角度变化量 (rad)
     * @param velocity 旋转速度 (rad/s)
     */
    void onKnobRotate(float delta_angle, float velocity);

    /**
     * @brief 处理按压事件
     * @param gesture 按压手势
     */
    void onPressGesture(int gesture);  // PressGesture enum

    /**
     * @brief 处理辅助按键
     */
    void onAuxButton(int button_id, bool long_press);

    /**
     * @brief 处理语音命令
     * @param command 语音命令文本
     */
    void onVoiceCommand(const char* command);

    /**
     * @brief 主循环更新
     */
    void update();

    /**
     * @brief 获取当前档位位置 (0~n-1)
     */
    int getDetentPosition() const { return detent_position_; }

    /**
     * @brief 获取总档位数
     */
    int getDetentTotal() const { return detent_total_; }

private:
    SystemState current_state_;
    SystemState previous_state_;
    ControlTarget control_target_;

    int detent_position_;   // 当前档位位置
    int detent_total_;      // 总档位数
    float accumulated_angle_; // 累积旋转角度

    uint32_t state_entry_ms_; // 进入当前状态的时间

    /**
     * @brief 进入状态时的回调
     */
    void onEnterState(SystemState state);

    /**
     * @brief 离开状态时的回调
     */
    void onExitState(SystemState state);

    /**
     * @brief 根据状态处理旋钮旋转
     */
    void handleRotationForState(float delta_angle, float velocity);

    /**
     * @brief 更新控制目标的值
     */
    void updateControlValue(int direction);
};

extern StateMachine g_state;

#endif // STATE_MACHINE_H
