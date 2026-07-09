/**
 * @file as5047p.cpp
 * @brief AS5047P 磁编码器驱动实现
 */

#include "as5047p.h"
#include "../../include/config.h"

AS5047P::AS5047P(int cs_pin, SPIClass& spi_bus)
    : cs_pin_(cs_pin)
    , spi_(spi_bus)
    , spi_settings_(10000000, MSBFIRST, SPI_MODE1)  // 10MHz, Mode 1
    , angle_rad_(0)
    , velocity_rad_s_(0)
    , turns_(0)
    , last_angle_raw_(0)
    , last_update_us_(0)
    , zero_offset_rad_(0)
    , initialized_(false)
{
}

AS5047P::~AS5047P() {}

bool AS5047P::begin() {
    DEBUG_PRINTLN("[AS5047P] Initializing...");

    pinMode(cs_pin_, OUTPUT);
    digitalWrite(cs_pin_, HIGH);

    spi_.begin();

    // 验证SPI通信
    if (!checkConnection()) {
        DEBUG_PRINTLN("[AS5047P] ERROR: No response from sensor!");
        return false;
    }

    // 读取初始角度
    readAngleRaw();

    // 检查错误
    uint16_t errors = readErrors();
    if (errors) {
        DEBUG_PRINTF("[AS5047P] WARNING: Error flags: 0x%04X\n", errors);
    }

    last_update_us_ = micros();
    initialized_ = true;

    DEBUG_PRINTLN("[AS5047P] Initialized successfully.");
    return true;
}

bool AS5047P::checkConnection() {
    // 连续读取几次，看是否得到稳定数据
    uint16_t val1 = readAngleRaw();
    delayMicroseconds(100);
    uint16_t val2 = readAngleRaw();

    // 如果两次读数完全相同，可能通信有问题
    if (val1 == 0 && val2 == 0) {
        return false;
    }

    // 检查磁场强度
    uint16_t mag = readMagneticField();
    if (mag == 0 || mag == 0xFFFF) {
        DEBUG_PRINTF("[AS5047P] Abnormal mag field: 0x%04X\n", mag);
        return false;
    }

    return true;
}

void AS5047P::update() {
    if (!initialized_) return;

    // 读取当前原始角度
    uint16_t current_raw = readAngleRaw();
    uint32_t now_us = micros();

    if (last_update_us_ == 0) {
        last_angle_raw_ = current_raw;
        last_update_us_ = now_us;
        return;
    }

    // 转换为弧度
    angle_rad_ = (float)current_raw / 16384.0f * TWO_PI;

    // 应用零位偏移
    angle_rad_ = fmod(angle_rad_ - zero_offset_rad_ + TWO_PI, TWO_PI);

    // 多圈计数 (检测过零)
    int16_t delta = (int16_t)(current_raw - last_angle_raw_);
    if (delta > 8192) {
        // 从接近360°转到接近0° -> 正向过零
        turns_--;
    } else if (delta < -8192) {
        // 从接近0°转到接近360° -> 反向过零
        turns_++;
    }

    // 速度估计 (使用时间差)
    float dt = (now_us - last_update_us_) * 1e-6f;
    if (dt > 0 && dt < 0.1f) {
        float angle_delta = (float)((int16_t)(current_raw - last_angle_raw_)) / 16384.0f * TWO_PI;
        // 低通滤波
        float alpha = 0.3f;
        velocity_rad_s_ = velocity_rad_s_ * (1.0f - alpha) + (angle_delta / dt) * alpha;
    }

    last_angle_raw_ = current_raw;
    last_update_us_ = now_us;
}

float AS5047P::readAngleDegrees() {
    return readAngleRaw() / 16384.0f * 360.0f;
}

float AS5047P::readAngleRadians() {
    return readAngleRaw() / 16384.0f * TWO_PI;
}

uint16_t AS5047P::readAngleRaw() {
    return spiRead(AS5047P_REG_ANGLECOM) & 0x3FFF; // 低14位
}

uint16_t AS5047P::readMagneticField() {
    return spiRead(AS5047P_REG_MAG) & 0x3FFF;
}

uint16_t AS5047P::readDiagnostics() {
    return spiRead(AS5047P_REG_DIAAGC);
}

uint16_t AS5047P::readErrors() {
    return spiRead(AS5047P_REG_ERRFL) & 0x3FFF;
}

float AS5047P::readVelocityRPS() {
    return velocity_rad_s_ / TWO_PI;
}

float AS5047P::readVelocityRadS() {
    return velocity_rad_s_;
}

void AS5047P::zeroCalibration() {
    // 读取当前角度作为零位
    uint16_t current = readAngleRaw();
    zero_offset_rad_ = (float)current / 16384.0f * TWO_PI;
    turns_ = 0;
    DEBUG_PRINTF("[AS5047P] Zero calibrated at angle %f rad\n", zero_offset_rad_);
}

uint16_t AS5047P::spiRead(uint16_t reg_addr) {
    // 构建SPI命令帧
    // [15]: PARC(1) [14]: R/W=1(read) [13:0]: address
    uint16_t cmd = 0x4000 | (reg_addr & 0x3FFF);
    cmd |= (calcParity(cmd) << 15);

    spi_.beginTransaction(spi_settings_);
    digitalWrite(cs_pin_, LOW);

    // 发送16位命令，接收16位数据
    uint16_t result = spi_.transfer16(cmd);

    digitalWrite(cs_pin_, HIGH);
    spi_.endTransaction();

    return result;
}

void AS5047P::spiWrite(uint16_t reg_addr, uint16_t data) {
    // 构建SPI写命令帧
    // [15]: PARC [14]: R/W=0(write) [13:0]: address
    uint16_t cmd = (reg_addr & 0x3FFF);
    cmd |= (calcParity(cmd) << 15);

    spi_.beginTransaction(spi_settings_);
    digitalWrite(cs_pin_, LOW);

    spi_.transfer16(cmd);
    // 写操作第二个16位是数据
    delayMicroseconds(1); // tCSH
    spi_.transfer16(data | (calcParity(data) << 15));

    digitalWrite(cs_pin_, HIGH);
    spi_.endTransaction();
}

uint16_t AS5047P::calcParity(uint16_t value) {
    // 计算偶数校验位 (16-bit中的1的个数)
    value = value & 0x7FFF; // 仅低15位参与校验
    value ^= value >> 8;
    value ^= value >> 4;
    value ^= value >> 2;
    value ^= value >> 1;
    return (~value) & 0x01; // 偶数校验 -> 补足到偶数个1
}

bool AS5047P::verifyParity(uint16_t value) {
    uint16_t data15 = value & 0x7FFF;
    uint16_t par = (value >> 15) & 0x01;
    uint16_t calc = calcParity(data15);
    return (par == calc);
}
