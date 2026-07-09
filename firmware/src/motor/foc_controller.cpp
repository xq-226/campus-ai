/**
 * @file foc_controller.cpp
 * @brief FOC控制器实现 - 基于SimpleFOC库
 */

#include "foc_controller.h"
#include <math.h>

// 全局单例
FOCController g_foc;

FOCController::FOCController()
    : motor_(nullptr)
    , driver_(nullptr)
    , sensor_(nullptr)
    , spi_enc_(nullptr)
    , mode_(FOCMode::DISABLED)
    , haptic_config_(HapticConfig::NONE)
    , enabled_(false)
    , calibrated_(false)
    , current_angle_(0)
    , current_velocity_(0)
    , target_angle_(0)
    , target_velocity_(0)
    , target_torque_(0)
    , voltage_q_(0)
    , current_q_(0)
    , detent_count_(HAPTIC_DEFAULT_DETENTS)
    , detent_strength_(HAPTIC_DETENT_STRENGTH)
    , damping_strength_(HAPTIC_DAMPING_STRENGTH)
    , angle_min_(-PI)
    , angle_max_(PI)
    , limits_enabled_(false)
    , vibration_intensity_(0)
    , vibration_end_ms_(0)
    , vibration_active_(false)
    , pos_p_(FOC_PID_P), pos_i_(FOC_PID_I), pos_d_(FOC_PID_D), pos_ramp_(FOC_PID_RAMP)
    , vel_p_(FOC_VEL_PID_P), vel_i_(FOC_VEL_PID_I), vel_d_(FOC_VEL_PID_D), vel_ramp_(FOC_VEL_PID_RAMP)
{
}

FOCController::~FOCController() {
    if (motor_) delete motor_;
    if (driver_) delete driver_;
    if (sensor_) delete sensor_;
    if (spi_enc_) delete spi_enc_;
}

bool FOCController::begin() {
    DEBUG_PRINTLN("[FOC] Initializing FOC controller...");

    if (!initDriver()) {
        DEBUG_PRINTLN("[FOC] ERROR: Driver initialization failed!");
        return false;
    }

    if (!initSensor()) {
        DEBUG_PRINTLN("[FOC] ERROR: Sensor initialization failed!");
        return false;
    }

    if (!initMotor()) {
        DEBUG_PRINTLN("[FOC] ERROR: Motor initialization failed!");
        return false;
    }

    DEBUG_PRINTLN("[FOC] FOC controller initialized successfully!");
    return true;
}

bool FOCController::initDriver() {
    DEBUG_PRINTLN("[FOC] Initializing TMC6300 driver (6-PWM)...");

    // 初始化6路PWM驱动
    // TMC6300 引脚映射: UH, UL, VH, VL, WH, WL
    driver_ = new BLDCDriver6PWM(
        PIN_MOTOR_UH, PIN_MOTOR_UL,
        PIN_MOTOR_VH, PIN_MOTOR_VL,
        PIN_MOTOR_WH, PIN_MOTOR_WL,
        PIN_MOTOR_ENABLE
    );

    // 配置PWM
    driver_->voltage_power_supply = MOTOR_MAX_VOLTAGE;
    driver_->voltage_limit = MOTOR_VOLTAGE_LIMIT;
    driver_->pwm_frequency = MOTOR_PWM_FREQUENCY;

    // 死区时间 (TMC6300 内部有自适应死区, 可设为0)
    driver_->dead_zone = 0.02f;

    int result = driver_->init();
    if (result != 0) {
        DEBUG_PRINTF("[FOC] Driver init failed with code: %d\n", result);
        return false;
    }

    DEBUG_PRINTLN("[FOC] TMC6300 driver initialized.");
    return true;
}

bool FOCController::initSensor() {
    DEBUG_PRINTLN("[FOC] Initializing AS5047P magnetic sensor (SPI)...");

    // 初始化SPI总线
    spi_enc_ = new SPIClass(HSPI);
    spi_enc_->begin(PIN_ENC_SCK, PIN_ENC_MISO, PIN_ENC_MOSI, PIN_ENC_CS);

    // 创建AS5047P传感器实例
    sensor_ = new MagneticSensorSPI(PIN_ENC_CS, AS5047P_SPI);

    // 配置传感器参数
    sensor_->spi = spi_enc_;
    sensor_->spi_frequency = 10000000; // 10MHz SPI

    int result = sensor_->init();
    if (result != 0) {
        DEBUG_PRINTF("[FOC] Sensor init failed with code: %d\n", result);
        return false;
    }

    DEBUG_PRINTLN("[FOC] AS5047P sensor initialized.");
    return true;
}

bool FOCController::initMotor() {
    DEBUG_PRINTLN("[FOC] Initializing BLDC motor...");

    motor_ = new BLDCMotor(MOTOR_POLE_PAIRS, MOTOR_PHASE_RESISTANCE, MOTOR_KV_RATING);

    // 连接驱动和传感器
    motor_->linkDriver(driver_);
    motor_->linkSensor(sensor_);

    // 配置FOC参数
    motor_->foc_modulation = FOCModulationType::SpaceVectorPWM;
    motor_->torque_controller = TorqueControlType::foc_current;
    motor_->controller = MotionControlType::torque; // 默认力矩模式

    // 位置环PID
    motor_->P_angle.P = pos_p_;
    motor_->P_angle.I = pos_i_;
    motor_->P_angle.D = pos_d_;
    motor_->P_angle.limit = MOTOR_CURRENT_LIMIT;
    motor_->P_angle.ramp = pos_ramp_;

    // 速度环PID
    motor_->PID_velocity.P = vel_p_;
    motor_->PID_velocity.I = vel_i_;
    motor_->PID_velocity.D = vel_d_;
    motor_->PID_velocity.limit = MOTOR_CURRENT_LIMIT;
    motor_->PID_velocity.ramp = vel_ramp_;

    // 电流环PID
    motor_->PID_current_q.P = 3.0f;
    motor_->PID_current_q.I = 300.0f;
    motor_->PID_current_q.D = 0.0f;
    motor_->PID_current_q.limit = MOTOR_VOLTAGE_LIMIT;
    motor_->PID_current_q.ramp = 0;

    motor_->PID_current_d.P = 3.0f;
    motor_->PID_current_d.I = 300.0f;
    motor_->PID_current_d.D = 0.0f;
    motor_->PID_current_d.limit = MOTOR_VOLTAGE_LIMIT;
    motor_->PID_current_d.ramp = 0;

    // 电机参数限制
    motor_->voltage_limit = MOTOR_VOLTAGE_LIMIT;
    motor_->current_limit = MOTOR_CURRENT_LIMIT;
    motor_->voltage_sensor_align = 1.0f;  // 校准电压

    // 速度观测器 (低通滤波器)
    motor_->LPF_velocity.Tf = 0.005f;  // 5ms 滤波

    int result = motor_->init();
    if (result != 0) {
        DEBUG_PRINTF("[FOC] Motor init failed with code: %d\n", result);
        return false;
    }

    // 初始化FOC
    result = motor_->initFOC();
    if (result != 0) {
        DEBUG_PRINTF("[FOC] FOC init failed with code: %d\n", result);
        return false;
    }

    DEBUG_PRINTLN("[FOC] Motor and FOC initialized.");
    return true;
}

void FOCController::calibrateSensor() {
    DEBUG_PRINTLN("[FOC] Calibrating sensor...");
    motor_->initFOC(); // SimpleFOC 内部会做传感器对齐
    calibrated_ = true;
    DEBUG_PRINTLN("[FOC] Sensor calibration complete.");
}

void FOCController::calibrateMotor() {
    DEBUG_PRINTLN("[FOC] Calibrating motor parameters...");
    // 测量相电阻和电感
    // SimpleFOC 不支持自动测量, 需要手动设置
    motor_->phase_resistance = MOTOR_PHASE_RESISTANCE;
    motor_->KV_rating = MOTOR_KV_RATING;
    DEBUG_PRINTLN("[FOC] Motor calibration complete.");
}

void FOCController::loop() {
    if (!enabled_ || motor_ == nullptr) return;

    // 运行FOC算法迭代
    motor_->loopFOC();

    // 获取当前状态
    current_angle_ = motor_->sensor->getAngle();
    current_velocity_ = motor_->sensor->getVelocity();
    voltage_q_ = motor_->voltage.q;
    current_q_ = motor_->current.q;

    // 根据模式执行控制
    float torque = 0;

    switch (mode_) {
        case FOCMode::DISABLED:
            // 自由旋转 - 不加力矩
            motor_->disable();
            return;

        case FOCMode::TORQUE:
            torque = target_torque_;
            break;

        case FOCMode::VELOCITY:
            // 速度模式 - 通过PID计算力矩
            motor_->controller = MotionControlType::velocity;
            motor_->target = target_velocity_;
            break;

        case FOCMode::POSITION:
            // 位置模式 - 通过级联PID计算力矩
            motor_->controller = MotionControlType::angle;
            motor_->target = target_angle_;
            break;

        case FOCMode::ANGLE_OPENLOOP:
            // 开环角度模式
            motor_->controller = MotionControlType::angle_openloop;
            motor_->target = target_angle_;
            break;

        case FOCMode::VELOCITY_OPENLOOP:
            // 开环速度模式
            motor_->controller = MotionControlType::velocity_openloop;
            motor_->target = target_velocity_;
            break;
    }

    // 叠加触觉反馈力矩
    if (mode_ == FOCMode::TORQUE) {
        torque += computeHapticTorque();
        motor_->controller = MotionControlType::torque;
        motor_->target = torque;
    }

    // 运动控制迭代
    motor_->move();
}

float FOCController::computeHapticTorque() {
    float torque = 0;

    switch (haptic_config_) {
        case HapticConfig::DETENTS:
            torque += computeDetentTorque(current_angle_);
            break;

        case HapticConfig::DAMPING:
            torque += computeDampingTorque(current_velocity_);
            break;

        case HapticConfig::ENDSTOP:
            torque += computeEndstopTorque(current_angle_);
            break;

        case HapticConfig::VIBRATION:
            torque += computeVibrationTorque();
            break;

        case HapticConfig::SPRING_RETURN:
            // 弹簧回弹: 力矩与偏离中心的角度成正比
            torque += -current_angle_ * detent_strength_ * MOTOR_CURRENT_LIMIT;
            break;

        case HapticConfig::BUMP:
            // 脉冲式碰撞反馈, 在 loop 外部触发
            break;

        default:
            break;
    }

    return torque;
}

float FOCController::computeDetentTorque(float angle) {
    if (detent_count_ <= 0) return 0;

    // 将连续角度映射到最近的档位
    float detent_angle = TWO_PI / detent_count_;
    float normalized = fmod(angle, TWO_PI);
    if (normalized < 0) normalized += TWO_PI;

    // 找到最近的档位
    int nearest = round(normalized / detent_angle);
    float detent_position = nearest * detent_angle;
    float error = normalized - detent_position;

    // 档位内死区: 在档位中心有一个"稳定"区域
    float deadband = detent_angle * HAPTIC_DETENT_WIDTH;
    float torque = 0;

    if (fabs(error) > deadband / 2) {
        // 偏离档位中心 -> 施加恢复力矩 (像磁力吸附效果)
        float direction = (error > 0) ? -1.0f : 1.0f;
        float distance = fabs(error) - deadband / 2;
        // 使用正弦函数模拟平滑档位过渡
        torque = direction * detent_strength_ * MOTOR_CURRENT_LIMIT
                 * sinf(distance / (detent_angle / 2) * PI);
    }

    return torque;
}

float FOCController::computeDampingTorque(float velocity) {
    // 粘滞阻尼: 力矩与速度成正比 (方向相反)
    return -velocity * damping_strength_ * MOTOR_CURRENT_LIMIT * 0.1f;
}

float FOCController::computeEndstopTorque(float angle) {
    if (!limits_enabled_) return 0;

    float torque = 0;
    float margin = 0.1f; // 软限位过渡区 (弧度)

    // 下限位
    if (angle < angle_min_ + margin) {
        float penetration = angle_min_ + margin - angle;
        float factor = penetration / margin;
        factor = constrain(factor, 0.0f, 1.0f);
        // 弹簧式限位: 越靠近极限, 阻力越大
        torque += factor * factor * HAPTIC_LIMIT_STRENGTH * MOTOR_CURRENT_LIMIT;
    }

    // 上限位
    if (angle > angle_max_ - margin) {
        float penetration = angle - (angle_max_ - margin);
        float factor = penetration / margin;
        factor = constrain(factor, 0.0f, 1.0f);
        torque -= factor * factor * HAPTIC_LIMIT_STRENGTH * MOTOR_CURRENT_LIMIT;
    }

    return torque;
}

float FOCController::computeVibrationTorque() {
    if (!vibration_active_) return 0;

    uint32_t now = millis();
    if (now > vibration_end_ms_) {
        vibration_active_ = false;
        return 0;
    }

    // 高频正弦波震动
    float freq = 80.0f; // 80Hz 震动频率
    float amplitude = vibration_intensity_ * MOTOR_CURRENT_LIMIT * 0.5f;
    return amplitude * sinf(now * 0.001f * freq * TWO_PI);
}

// ============================================================
// 公共控制函数
// ============================================================

void FOCController::setMode(FOCMode mode) {
    if (!enabled_ && mode != FOCMode::DISABLED) {
        enable();
    }
    mode_ = mode;
    DEBUG_PRINTF("[FOC] Mode set to: %d\n", (int)mode);
}

void FOCController::enable() {
    if (motor_) {
        motor_->enable();
        enabled_ = true;
    }
    DEBUG_PRINTLN("[FOC] Motor enabled.");
}

void FOCController::disable() {
    if (motor_) {
        motor_->disable();
        enabled_ = false;
        mode_ = FOCMode::DISABLED;
    }
    DEBUG_PRINTLN("[FOC] Motor disabled.");
}

void FOCController::setTargetAngle(float angle_rad) {
    target_angle_ = angle_rad;
}

void FOCController::setTorque(float torque) {
    target_torque_ = torque;
}

void FOCController::setTargetVelocity(float velocity_rad_s) {
    target_velocity_ = velocity_rad_s;
}

void FOCController::setHapticConfig(HapticConfig config) {
    haptic_config_ = config;
}

void FOCController::setDetentCount(int count) {
    detent_count_ = max(0, min(count, 64));
}

void FOCController::setDetentStrength(float strength) {
    detent_strength_ = constrain(strength, 0.0f, 1.0f);
}

void FOCController::setDampingStrength(float strength) {
    damping_strength_ = constrain(strength, 0.0f, 1.0f);
}

void FOCController::setAngleLimits(float min_rad, float max_rad) {
    angle_min_ = min_rad;
    angle_max_ = max_rad;
    limits_enabled_ = true;
}

void FOCController::triggerVibration(float intensity, uint32_t duration_ms) {
    vibration_intensity_ = constrain(intensity, 0.0f, 1.0f);
    vibration_end_ms_ = millis() + duration_ms;
    vibration_active_ = true;
    if (haptic_config_ != HapticConfig::VIBRATION) {
        haptic_config_ = HapticConfig::VIBRATION;
    }
}

void FOCController::triggerBump(float intensity) {
    // 短促的脉冲力矩
    float bump_strength = constrain(intensity, 0.0f, 1.0f) * MOTOR_CURRENT_LIMIT;
    target_torque_ = bump_strength;
    // 在下次 loop 时重置 (通过定时器或标志位)
}

void FOCController::setPositionPID(float p, float i, float d, float ramp) {
    motor_->P_angle.P = p;
    motor_->P_angle.I = i;
    motor_->P_angle.D = d;
    motor_->P_angle.ramp = ramp;
}

void FOCController::setVelocityPID(float p, float i, float d, float ramp) {
    motor_->PID_velocity.P = p;
    motor_->PID_velocity.I = i;
    motor_->PID_velocity.D = d;
    motor_->PID_velocity.ramp = ramp;
}
