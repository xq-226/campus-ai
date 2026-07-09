/**
 * @file foc_controller.h
 * @brief FOC (Field-Oriented Control) 电机控制器
 *
 * 基于 SimpleFOC 库驱动 TMC6300 + AS5047P 实现三相无刷电机 FOC 控制。
 * 支持: 位置模式、速度模式、力矩模式、开环模式
 * 用于实现旋钮的可编程力反馈: 阻尼、档位、限位、震动效果
 */

#ifndef FOC_CONTROLLER_H
#define FOC_CONTROLLER_H

#include <Arduino.h>
#include <SimpleFOC.h>
#include "../include/config.h"

// ============================================================
// FOC 运行模式
// ============================================================
enum class FOCMode {
    DISABLED = 0,       // 禁用 (自由旋转)
    TORQUE,             // 力矩模式 (恒定力矩)
    VELOCITY,           // 速度模式 (恒定速度)
    POSITION,           // 位置模式 (转到目标位置)
    ANGLE_OPENLOOP,     // 开环角度模式 (步进)
    VELOCITY_OPENLOOP,  // 开环速度模式
};

// ============================================================
// 触觉效果类型
// ============================================================
enum class HapticConfig {
    NONE = 0,           // 无特殊效果
    DETENTS,            // 档位模式 (有级旋转)
    DAMPING,            // 阻尼模式 (粘滞感)
    SPRING_RETURN,      // 弹簧回弹模式
    VIBRATION,          // 震动模式
    ENDSTOP,            // 限位模式 (硬停止)
    BUMP,               // 碰撞反馈
};

// ============================================================
// FOCController 类
// ============================================================
class FOCController {
public:
    FOCController();
    ~FOCController();

    /**
     * @brief 初始化FOC控制器
     * @return 初始化是否成功
     */
    bool begin();

    /**
     * @brief 运行FOC控制循环 (需高频调用, 0.5~1ms)
     */
    void loop();

    // ----- 模式控制 -----
    void setMode(FOCMode mode);
    FOCMode getMode() const { return mode_; }

    /** @brief 禁用电机 (自由旋转) */
    void disable();

    /** @brief 启用电机 */
    void enable();

    // ----- 位置控制 -----
    /** @brief 设置目标角度 (弧度) */
    void setTargetAngle(float angle_rad);

    /** @brief 获取当前角度 (弧度) */
    float getAngle() const { return current_angle_; }

    /** @brief 获取当前速度 (rad/s) */
    float getVelocity() const { return current_velocity_; }

    // ----- 力矩控制 -----
    /** @brief 设置目标力矩 (N·m, 有方向) */
    void setTorque(float torque);

    // ----- 速度控制 -----
    /** @brief 设置目标速度 (rad/s) */
    void setTargetVelocity(float velocity_rad_s);

    // ----- 触觉效果参数 -----
    /** @brief 设置触觉效果类型 */
    void setHapticConfig(HapticConfig config);

    /** @brief 设置档位数量 (仅 DETENTS 模式) */
    void setDetentCount(int count);

    /** @brief 设置档位强度 (0.0~1.0) */
    void setDetentStrength(float strength);

    /** @brief 设置阻尼强度 (0.0~1.0) */
    void setDampingStrength(float strength);

    /** @brief 设置限位角度范围 [min, max] (弧度) */
    void setAngleLimits(float min_rad, float max_rad);

    /** @brief 触发震动效果 */
    void triggerVibration(float intensity, uint32_t duration_ms);

    /** @brief 触发碰撞反馈 */
    void triggerBump(float intensity);

    // ----- PID参数调整 -----
    void setPositionPID(float p, float i, float d, float ramp);
    void setVelocityPID(float p, float i, float d, float ramp);

    // ----- 状态查询 -----
    bool isEnabled() const { return enabled_; }
    bool isCalibrated() const { return calibrated_; }
    float getMotorVoltage() const { return voltage_q_; }
    float getMotorCurrent() const { return current_q_; }

    // ----- 校准 -----
    void calibrateSensor();
    void calibrateMotor();

private:
    // 硬件实例
    BLDCMotor* motor_;              // 无刷电机
    BLDCDriver6PWM* driver_;       // 6路PWM驱动 (TMC6300)
    MagneticSensorSPI* sensor_;    // 磁编码器 (AS5047P)
    SPIClass* spi_enc_;            // 编码器SPI总线

    // FOC控制参数
    FOCMode mode_;
    HapticConfig haptic_config_;
    bool enabled_;
    bool calibrated_;

    // 实时状态
    float current_angle_;           // 当前电气角度 (rad)
    float current_velocity_;        // 当前速度 (rad/s)
    float target_angle_;            // 目标角度 (rad)
    float target_velocity_;         // 目标速度 (rad/s)
    float target_torque_;           // 目标力矩
    float voltage_q_;               // Q轴电压
    float current_q_;               // Q轴电流

    // 触觉参数
    int detent_count_;              // 档位数量
    float detent_strength_;         // 档位强度
    float damping_strength_;        // 阻尼强度
    float angle_min_, angle_max_;   // 角度范围
    bool limits_enabled_;           // 限位使能

    // 震动参数
    float vibration_intensity_;     // 震动强度
    uint32_t vibration_end_ms_;     // 震动结束时间
    bool vibration_active_;

    // PID参数
    float pos_p_, pos_i_, pos_d_, pos_ramp_;
    float vel_p_, vel_i_, vel_d_, vel_ramp_;

    /**
     * @brief 计算触觉反馈力矩
     * @return 触觉反馈力矩值 (叠加在目标力矩上)
     */
    float computeHapticTorque();

    /**
     * @brief 计算档位反馈力矩
     */
    float computeDetentTorque(float angle);

    /**
     * @brief 计算阻尼反馈力矩
     */
    float computeDampingTorque(float velocity);

    /**
     * @brief 计算限位反馈力矩
     */
    float computeEndstopTorque(float angle);

    /**
     * @brief 计算震动反馈力矩
     */
    float computeVibrationTorque();

    /**
     * @brief 初始化外设
     */
    bool initDriver();
    bool initSensor();
    bool initMotor();
};

// 全局单例
extern FOCController g_foc;

#endif // FOC_CONTROLLER_H
