/**
 * @file ocr_engine.h
 * @brief 文字识别引擎 (OCR)
 *
 * 对摄像头捕获的图像进行文字识别，支持:
 *   - 药品说明文字识别 (药名/用法用量)
 *   - 菜单内容识别 (餐厅菜单朗读)
 *   - 路牌/门牌号识别
 *   - 通用文字识别
 *
 * 实现方式:
 *   - 本地: 使用 ESP32-P4 的 AI 加速器 + TFLite Micro OCR 模型 (轻量级)
 *   - 云端: 通过 WiFi 调用百度OCR / 腾讯OCR API (高精度)
 */

#ifndef OCR_ENGINE_H
#define OCR_ENGINE_H

#include <Arduino.h>
#include "ov2640.h"

// ============================================================
// OCR 识别模式
// ============================================================
enum class OCRMode {
    MEDICINE,       // 药品说明 (专注药名/剂量)
    MENU,           // 菜单识别 (菜名/价格)
    SIGNAGE,        // 路牌/标牌
    GENERAL,        // 通用文字识别
    DOCUMENT,       // 文档识别 (多行文本)
};

// ============================================================
// OCR 引擎类
// ============================================================
class OCREngine {
public:
    OCREngine(OV2640Camera& camera);

    /**
     * @brief 初始化OCR引擎
     */
    bool begin();

    /**
     * @brief 执行文字识别
     * @param mode 识别模式
     * @param result 输出识别结果
     * @param use_cloud 是否使用云端API (true=云端高精度, false=本地快速)
     */
    bool recognize(OCRMode mode, OCRResult& result, bool use_cloud = false);

    /**
     * @brief 识别药品说明
     */
    bool recognizeMedicine(OCRResult& result);

    /**
     * @brief 识别菜单
     */
    bool recognizeMenu(OCRResult& result);

    /**
     * @brief 识别路牌
     */
    bool recognizeSignage(OCRResult& result);

    /**
     * @brief 通用文字识别
     */
    bool recognizeGeneral(OCRResult& result);

    /**
     * @brief 设置云端API密钥
     */
    void setCloudAPIKey(const char* api_key, const char* secret_key);

    /**
     * @brief 获取最后一次识别结果
     */
    const OCRResult& getLastResult() const { return last_result_; }

private:
    OV2640Camera& camera_;
    OCRResult last_result_;

    String cloud_api_key_;
    String cloud_secret_key_;

    /**
     * @brief 本地TFLite推理 (轻量级)
     */
    bool localInference(camera_fb_t* fb, OCRMode mode, OCRResult& result);

    /**
     * @brief 云端API调用
     */
    bool cloudRecognize(camera_fb_t* fb, OCRMode mode, OCRResult& result);

    /**
     * @brief 图像预处理 (灰度化/二值化/去噪)
     */
    void preprocessImage(uint8_t* data, size_t len, int width, int height);

    /**
     * @brief 后处理OCR结果 (过滤/格式化)
     */
    void postprocessResult(OCRResult& result, OCRMode mode);
};

#endif // OCR_ENGINE_H
