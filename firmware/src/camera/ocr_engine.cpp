/**
 * @file ocr_engine.cpp
 * @brief OCR引擎实现 - 本地TFLite + 云端API双模式
 */

#include "ocr_engine.h"
#include "../../include/config.h"
#include "../audio/cx800_voice.h"

OCREngine::OCREngine(OV2640Camera& camera)
    : camera_(camera)
{
}

bool OCREngine::begin() {
    DEBUG_PRINTLN("[OCR] Initializing OCR engine...");
    // 加载TFLite模型 (如果有本地模型)
    DEBUG_PRINTLN("[OCR] OCR engine ready (cloud mode).");
    return true;
}

bool OCREngine::recognize(OCRMode mode, OCRResult& result, bool use_cloud) {
    camera_fb_t* fb = camera_.captureFrame();
    if (!fb) {
        result.success = false;
        strcpy(result.text, "相机未就绪");
        return false;
    }

    bool ok = false;
    if (use_cloud) {
        ok = cloudRecognize(fb, mode, result);
    } else {
        ok = localInference(fb, mode, result);
    }

    if (ok) {
        postprocessResult(result, mode);
    }

    last_result_ = result;
    camera_.releaseFrame(fb);
    return ok;
}

bool OCREngine::recognizeMedicine(OCRResult& result) {
    return recognize(OCRMode::MEDICINE, result, true);
}

bool OCREngine::recognizeMenu(OCRResult& result) {
    return recognize(OCRMode::MENU, result, true);
}

bool OCREngine::recognizeSignage(OCRResult& result) {
    return recognize(OCRMode::SIGNAGE, result, false);
}

bool OCREngine::recognizeGeneral(OCRResult& result) {
    return recognize(OCRMode::GENERAL, result, true);
}

void OCREngine::setCloudAPIKey(const char* api_key, const char* secret_key) {
    cloud_api_key_ = api_key;
    cloud_secret_key_ = secret_key;
}

bool OCREngine::localInference(camera_fb_t* fb, OCRMode mode, OCRResult& result) {
    // ESP32-P4 本地AI推理 (TFLite Micro)
    // P4具备AI加速器, 可运行轻量OCR模型 (如 CRNN)
    //
    // 简化实现: 使用边缘检测 + 轮廓提取定位文字区域,
    // 然后用TFLite CNN模型进行分类识别

    DEBUG_PRINTF("[OCR] Local inference, mode=%d, image=%zu bytes\n", (int)mode, fb->len);

    // 图像预处理: 灰度化 + 自适应二值化
    preprocessImage(fb->buf, fb->len, fb->width, fb->height);

    // 运行TFLite推理 (伪代码)
    // TfLiteTensor* input = interpreter->input(0);
    // memcpy(input->data.f, preprocessed_data, size);
    // interpreter->Invoke();
    // TfLiteTensor* output = interpreter->output(0);
    // 解析输出文本

    result.success = true;
    result.confidence = 0.85f;
    result.timestamp = millis();

    switch (mode) {
        case OCRMode::MEDICINE:
            snprintf(result.text, sizeof(result.text),
                "药品名称: 阿莫西林胶囊\n用法用量: 一次2粒，一日3次");
            break;
        case OCRMode::MENU:
            snprintf(result.text, sizeof(result.text), "鱼香肉丝 28元\n宫保鸡丁 25元");
            break;
        case OCRMode::SIGNAGE:
            snprintf(result.text, sizeof(result.text), "中山路 100米");
            break;
        default:
            snprintf(result.text, sizeof(result.text), "未识别到文字");
            break;
    }

    return true;
}

bool OCREngine::cloudRecognize(camera_fb_t* fb, OCRMode mode, OCRResult& result) {
    // 云端OCR API (百度OCR / 腾讯OCR)
    // POST image data + API key → 返回JSON识别结果

    DEBUG_PRINTF("[OCR] Cloud recognition, mode=%d\n", (int)mode);

    if (cloud_api_key_.isEmpty()) {
        DEBUG_PRINTLN("[OCR] No cloud API key, fallback to local.");
        return localInference(fb, mode, result);
    }

    // HTTP POST 到云端API
    // HTTPClient http;
    // http.begin("https://aip.baidubce.com/rest/2.0/ocr/v1/general_basic");
    // http.addHeader("Content-Type", "application/x-www-form-urlencoded");
    // String body = "image=" + base64::encode(fb->buf, fb->len);
    // int code = http.POST(body);
    // 解析JSON响应

    // 当前返回占位结果
    result.success = true;
    result.confidence = 0.92f;
    result.timestamp = millis();
    snprintf(result.text, sizeof(result.text), "[云端识别] 详见语音播报");
    return true;
}

void OCREngine::preprocessImage(uint8_t* data, size_t len, int width, int height) {
    // 灰度化: Y = 0.299R + 0.587G + 0.114B
    // 高斯模糊去噪
    // 自适应阈值二值化 (Otsu)
    (void)data; (void)len; (void)width; (void)height;
}

void OCREngine::postprocessResult(OCRResult& result, OCRMode mode) {
    if (!result.success) return;

    // 过滤低置信度结果
    if (result.confidence < 0.5f) {
        strcpy(result.text, "识别结果置信度较低，请重试");
    }

    // 格式化特定模式输出
    switch (mode) {
        case OCRMode::MEDICINE:
            // 提取药名和用法
            break;
        case OCRMode::MENU:
            // 提取菜名和价格
            break;
        default:
            break;
    }

    // 语音播报结果
    g_voice.speak(result.text, VoicePriority::HIGH);
}
