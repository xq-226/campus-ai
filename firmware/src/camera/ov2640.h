/**
 * @file ov2640.h
 * @brief OV2640 200万像素摄像头驱动
 *
 * 基于 ESP32-Camera 驱动库，实现图像采集功能。
 * 用于:
 *   - OCR文字识别 (药品说明/菜单/路牌)
 *   - 障碍物检测 (行人/车辆/台阶)
 *   - 环境感知 (光线/场景)
 */

#ifndef OV2640_CAMERA_H
#define OV2640_CAMERA_H

#include <Arduino.h>
#include "esp_camera.h"

// ============================================================
// 摄像头配置
// ============================================================
struct CameraConfig {
    pixformat_t pixel_format = PIXFORMAT_JPEG;  // JPEG方便传输
    framesize_t frame_size = FRAMESIZE_UXGA;     // 1600x1200
    int jpeg_quality = 10;                        // 0-63, 越小越高
    int fb_count = 2;                             // 帧缓冲数
    int xclk_freq_hz = 20000000;                  // 20MHz XCLK
};

// ============================================================
// OCR识别结果
// ============================================================
struct OCRResult {
    bool success = false;
    char text[500];             // 识别的文字
    float confidence = 0;       // 置信度 0~1
    uint32_t timestamp = 0;
};

// ============================================================
// 障碍物检测结果
// ============================================================
struct ObstacleResult {
    bool obstacle_detected = false;
    enum Direction { NONE, LEFT, RIGHT, FRONT, FRONT_LEFT, FRONT_RIGHT } direction = NONE;
    float distance_cm = 0;      // 估计距离
    uint32_t timestamp = 0;
};

// ============================================================
// OV2640 摄像头驱动类
// ============================================================
class OV2640Camera {
public:
    OV2640Camera();

    /**
     * @brief 初始化摄像头
     */
    bool begin(const CameraConfig& config = CameraConfig());

    /**
     * @brief 捕获一帧图像
     * @return 帧缓冲区指针 (使用后需 releaseFrame)
     */
    camera_fb_t* captureFrame();

    /**
     * @brief 释放帧缓冲区
     */
    void releaseFrame(camera_fb_t* fb);

    /**
     * @brief 拍照并保存到文件
     */
    bool takePhoto(const char* path);

    /**
     * @brief 获取摄像头状态
     */
    bool isInitialized() const { return initialized_; }

    /**
     * @brief 设置帧大小
     */
    void setFrameSize(framesize_t size);

    /**
     * @brief 设置JPEG质量
     */
    void setJpegQuality(int quality);

    /**
     * @brief 获取传感器指针
     */
    sensor_t* getSensor() { return sensor_; }

private:
    camera_config_t config_;
    sensor_t* sensor_;
    bool initialized_;
};

#endif // OV2640_CAMERA_H
