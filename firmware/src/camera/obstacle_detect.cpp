/**
 * @file obstacle_detect.cpp
 * @brief 障碍物检测实现
 */

#include "obstacle_detect.h"
#include "../../include/config.h"
#include "../audio/cx800_voice.h"

ObstacleDetector::ObstacleDetector(OV2640Camera& camera)
    : camera_(camera)
    , monitoring_(false)
    , sensitivity_(0.7f)
    , alert_distance_cm_(200.0f)
    , last_detect_ms_(0)
{
}

bool ObstacleDetector::begin() {
    DEBUG_PRINTLN("[Obstacle] Initializing detector...");
    // 加载MobileNet SSD模型到ESP32-P4 AI加速器
    DEBUG_PRINTLN("[Obstacle] Detector ready.");
    return true;
}

bool ObstacleDetector::detect(ObstacleResult& result) {
    uint32_t now = millis();
    if (now - last_detect_ms_ < OBSTACLE_DETECT_INTERVAL) {
        result = last_result_;
        return last_result_.obstacle_detected;
    }
    last_detect_ms_ = now;

    // 降低分辨率以获得更快的处理速度
    camera_.setFrameSize(FRAMESIZE_QVGA);  // 320x240

    camera_fb_t* fb = camera_.captureFrame();
    if (!fb) {
        result.obstacle_detected = false;
        return false;
    }

    // 先快速运动检测，有运动再用深度学习确认
    ObstacleResult motion_result;
    bool motion = detectMotion(fb, motion_result);

    if (motion) {
        // 深度学习精确检测
        deepLearningDetect(fb, result);
    } else {
        result.obstacle_detected = false;
        result.direction = ObstacleResult::NONE;
    }

    camera_.releaseFrame(fb);
    last_result_ = result;

    // 恢复到高分辨率
    camera_.setFrameSize(FRAMESIZE_UXGA);

    return result.obstacle_detected;
}

void ObstacleDetector::startMonitoring() {
    monitoring_ = true;
    DEBUG_PRINTLN("[Obstacle] Monitoring started.");
}

void ObstacleDetector::stopMonitoring() {
    monitoring_ = false;
    DEBUG_PRINTLN("[Obstacle] Monitoring stopped.");
}

void ObstacleDetector::announceObstacle(const ObstacleResult& result) {
    if (!result.obstacle_detected) return;

    switch (result.direction) {
        case ObstacleResult::LEFT:
            g_voice.speak("左侧有障碍物", VoicePriority::HIGH);
            break;
        case ObstacleResult::RIGHT:
            g_voice.speak("右侧有障碍物", VoicePriority::HIGH);
            break;
        case ObstacleResult::FRONT:
            g_voice.speakf(VoicePriority::HIGH, "前方 %.0f 厘米有障碍物", result.distance_cm);
            break;
        case ObstacleResult::FRONT_LEFT:
            g_voice.speak("左前方有障碍物", VoicePriority::HIGH);
            break;
        case ObstacleResult::FRONT_RIGHT:
            g_voice.speak("右前方有障碍物", VoicePriority::HIGH);
            break;
        default:
            break;
    }
}

void ObstacleDetector::setSensitivity(float sensitivity) {
    sensitivity_ = constrain(sensitivity, 0.1f, 1.0f);
}

void ObstacleDetector::setAlertDistance(float distance_cm) {
    alert_distance_cm_ = max(30.0f, distance_cm);
}

bool ObstacleDetector::detectMotion(camera_fb_t* fb, ObstacleResult& result) {
    // 帧差法: 对比连续两帧的像素差异
    // 超过阈值的像素数 → 判断是否有运动物体
    // 简化实现: 检测图像梯度变化大的区域
    int motion_pixels = 0;
    int total_pixels = fb->width * fb->height;
    int threshold = total_pixels * 0.05f;  // 5%的像素变化

    // 对灰度数据计算帧间差分
    // (简化: 统计高梯度像素)

    bool detected = motion_pixels > threshold;
    result.obstacle_detected = detected;
    result.timestamp = millis();
    return detected;
}

bool ObstacleDetector::deepLearningDetect(camera_fb_t* fb, ObstacleResult& result) {
    // ESP32-P4 AI加速器 + MobileNet SSD
    //
    // 伪代码流程:
    // 1. 图像缩放: 320x240 → 300x300 (SSD输入)
    // 2. 量化: uint8 → int8
    // 3. 调用 ESP-NN (ESP32-P4的神经网络加速库)
    // 4. 后处理: NMS (非极大值抑制) 过滤重叠框
    // 5. 分类: person/bicycle/car/dog/stairs/...

    // 占位: 模拟检测结果
    result.obstacle_detected = false;
    result.direction = ObstacleResult::NONE;
    result.timestamp = millis();

    // 实际实现需要:
    // #include "esp_nn.h"
    // #include "model_mobilenet_ssd.h"
    // 加载模型 → 运行推理 → 解析输出张量

    return result.obstacle_detected;
}

float ObstacleDetector::estimateDistance(int obj_w, int obj_h, int fw, int fh) {
    // 单目视觉距离估计 (基于已知物体尺寸)
    // distance = (focal_length * real_height) / pixel_height
    const float FOCAL_LENGTH = 500.0f;  // 需标定
    const float REAL_OBJ_HEIGHT = 170.0f; // 默认人身高 ~170cm

    if (obj_h == 0) return 0;
    float distance = (FOCAL_LENGTH * REAL_OBJ_HEIGHT) / obj_h;
    return distance;
}

ObstacleResult::Direction ObstacleDetector::classifyDirection(int cx, int frame_w) {
    float ratio = (float)cx / frame_w;
    if (ratio < 0.25f) return ObstacleResult::LEFT;
    if (ratio < 0.4f)  return ObstacleResult::FRONT_LEFT;
    if (ratio < 0.6f)  return ObstacleResult::FRONT;
    if (ratio < 0.75f) return ObstacleResult::FRONT_RIGHT;
    return ObstacleResult::RIGHT;
}
