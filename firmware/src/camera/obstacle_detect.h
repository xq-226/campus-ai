/**
 * @file obstacle_detect.h
 * @brief 障碍物检测系统
 *
 * 基于摄像头图像实时识别行进路径上的障碍物:
 *   - 行人/物体检测
 *   - 台阶/路缘检测
 *   - 距离估计
 *   - 语音告警提示
 *
 * 实现: ESP32-P4 本地 AI 推理 + 超声波/红外传感器辅助
 */

#ifndef OBSTACLE_DETECT_H
#define OBSTACLE_DETECT_H

#include <Arduino.h>
#include "ov2640.h"

class ObstacleDetector {
public:
    ObstacleDetector(OV2640Camera& camera);

    /**
     * @brief 初始化检测器
     */
    bool begin();

    /**
     * @brief 执行一次障碍检测
     * @param result 输出检测结果
     */
    bool detect(ObstacleResult& result);

    /**
     * @brief 持续监控模式 (后台任务)
     */
    void startMonitoring();
    void stopMonitoring();
    bool isMonitoring() const { return monitoring_; }

    /**
     * @brief 获取检测结果并语音播报
     */
    void announceObstacle(const ObstacleResult& result);

    /**
     * @brief 设置检测灵敏度 (0~1)
     */
    void setSensitivity(float sensitivity);

    /**
     * @brief 设置告警距离阈值 (cm)
     */
    void setAlertDistance(float distance_cm);

private:
    OV2640Camera& camera_;
    ObstacleResult last_result_;
    bool monitoring_;
    float sensitivity_;
    float alert_distance_cm_;
    uint32_t last_detect_ms_;

    /**
     * @brief 帧差法运动检测 (快速)
     */
    bool detectMotion(camera_fb_t* fb, ObstacleResult& result);

    /**
     * @brief 深度学习目标检测 (准确但慢)
     * 使用 ESP32-P4 AI加速器 + MobileNet SSD
     */
    bool deepLearningDetect(camera_fb_t* fb, ObstacleResult& result);

    /**
     * @brief 距离估计 (基于单目视觉)
     */
    float estimateDistance(int obj_width_px, int obj_height_px, int frame_width, int frame_height);

    /**
     * @brief 判断障碍物方向
     */
    ObstacleResult::Direction classifyDirection(int obj_center_x, int frame_width);
};

#endif // OBSTACLE_DETECT_H
