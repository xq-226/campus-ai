/**
 * @file as5047p.h
 * @brief AS5047P 14-bit磁编码器驱动
 *
 * AS5047P 是一款14位分辨率磁性旋转位置传感器，通过SPI接口通信。
 * 用于FOC控制的位置和速度反馈。
 *
 * 特性:
 * - 14-bit 绝对角度 (0~16383)
 * - 最大SPI时钟: 10MHz
 * - 动态角度误差补偿 (DAEC)
 * - 支持UVW换向输出
 * - SPI菊花链支持
 */

#ifndef AS5047P_SENSOR_H
#define AS5047P_SENSOR_H

#include <Arduino.h>
#include <SPI.h>

// ============================================================
// AS5047P 寄存器地址
// ============================================================
#define AS5047P_REG_NOP         0x0000  // 空操作
#define AS5047P_REG_ERRFL       0x0001  // 错误标志
#define AS5047P_REG_PROG        0x0003  // 编程控制
#define AS5047P_REG_DIAAGC      0x3FFC  // 诊断+AGC
#define AS5047P_REG_MAG         0x3FFD  // 磁场强度
#define AS5047P_REG_ANGLEUNC    0x3FFE  // 未补偿角度
#define AS5047P_REG_ANGLECOM    0x3FFF  // 补偿后角度 (推荐读取)

// SPI命令帧格式 (16-bit)
// [15]: PARC (偶数校验)
// [14]: R/W (0=写, 1=读)
// [13:0]: 寄存器地址

// 错误标志位
#define AS5047P_ERR_PARITY      0x4000
#define AS5047P_ERR_FRAMING     0x2000
#define AS5047P_ERR_COMMAND     0x1000
#define AS5047P_ERR_OVERSPEED   0x0800
#define AS5047P_ERR_MAG_LOW     0x0400
#define AS5047P_ERR_MAG_HIGH    0x0200

// ============================================================
// AS5047P 驱动类
// ============================================================
class AS5047P {
public:
    /**
     * @param cs_pin SPI片选引脚
     * @param spi_bus SPI总线引用
     */
    AS5047P(int cs_pin, SPIClass& spi_bus = SPI);
    ~AS5047P();

    /**
     * @brief 初始化传感器
     * @return 是否成功
     */
    bool begin();

    /**
     * @brief 读取当前角度 (度, 0~360)
     */
    float readAngleDegrees();

    /**
     * @brief 读取当前角度 (弧度, 0~2PI)
     */
    float readAngleRadians();

    /**
     * @brief 读取原始角度值 (0~16383)
     */
    uint16_t readAngleRaw();

    /**
     * @brief 读取磁场强度 (用于诊断)
     * @return 磁场强度 (0~65535)
     */
    uint16_t readMagneticField();

    /**
     * @brief 读取诊断和AGC
     */
    uint16_t readDiagnostics();

    /**
     * @brief 读取错误标志
     */
    uint16_t readErrors();

    /**
     * @brief 检查传感器连接
     * @return true=连接正常
     */
    bool checkConnection();

    /**
     * @brief 读取速度 (转/秒)
     */
    float readVelocityRPS();

    /**
     * @brief 读取速度 (弧度/秒)
     */
    float readVelocityRadS();

    /**
     * @brief 更新角度和速度估计 (需高频调用)
     */
    void update();

    /**
     * @brief 获取最近一次读取的角度 (弧度)
     */
    float getAngle() const { return angle_rad_; }

    /**
     * @brief 获取最近一次读取的速度 (rad/s)
     */
    float getVelocity() const { return velocity_rad_s_; }

    /**
     * @brief 获取累计转数 (用于多圈)
     */
    int32_t getTurns() const { return turns_; }

    /**
     * @brief 获取绝对多圈角度 (rad, 包含转数)
     */
    float getTotalAngle() const { return angle_rad_ + turns_ * TWO_PI; }

    /**
     * @brief 零位校准 (将当前角度设为零度)
     */
    void zeroCalibration();

private:
    int cs_pin_;
    SPIClass& spi_;
    SPISettings spi_settings_;

    float angle_rad_;
    float velocity_rad_s_;
    int32_t turns_;

    uint16_t last_angle_raw_;
    uint32_t last_update_us_;
    float zero_offset_rad_;

    bool initialized_;

    /**
     * @brief SPI读取寄存器
     * @param reg_addr 14-bit寄存器地址
     * @return 16-bit数据
     */
    uint16_t spiRead(uint16_t reg_addr);

    /**
     * @brief SPI写入寄存器
     */
    void spiWrite(uint16_t reg_addr, uint16_t data);

    /**
     * @brief 计算偶数校验位
     */
    uint16_t calcParity(uint16_t value);

    /**
     * @brief 验证读回数据的校验位
     */
    bool verifyParity(uint16_t value);
};

#endif // AS5047P_SENSOR_H
