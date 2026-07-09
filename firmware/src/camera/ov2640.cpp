/**
 * @file ov2640.cpp
 * @brief OV2640摄像头驱动实现
 * 引脚配置来自config.h中的ESP32-P4 DVP定义
 */

#include "ov2640.h"
#include "../../include/config.h"

OV2640Camera::OV2640Camera()
    : sensor_(nullptr), initialized_(false)
{
}

bool OV2640Camera::begin(const CameraConfig& cfg) {
    DEBUG_PRINTLN("[OV2640] Initializing...");

    config_.ledc_channel = LEDC_CHANNEL_0;
    config_.ledc_timer = LEDC_TIMER_0;
    config_.pin_d0 = PIN_CAM_D0;
    config_.pin_d1 = PIN_CAM_D1;
    config_.pin_d2 = PIN_CAM_D2;
    config_.pin_d3 = PIN_CAM_D3;
    config_.pin_d4 = PIN_CAM_D4;
    config_.pin_d5 = PIN_CAM_D5;
    config_.pin_d6 = PIN_CAM_D6;
    config_.pin_d7 = PIN_CAM_D7;
    config_.pin_xclk = PIN_CAM_XCLK;
    config_.pin_pclk = PIN_CAM_PCLK;
    config_.pin_vsync = PIN_CAM_VSYNC;
    config_.pin_href = PIN_CAM_HREF;
    config_.pin_sccb_sda = PIN_CAM_SDA;
    config_.pin_sccb_scl = PIN_CAM_SCL;
    config_.pin_reset = PIN_CAM_RESET;
    config_.pin_pwdn = PIN_CAM_PWDN;

    config_.xclk_freq_hz = cfg.xclk_freq_hz;
    config_.pixel_format = cfg.pixel_format;
    config_.frame_size = cfg.frame_size;
    config_.jpeg_quality = cfg.jpeg_quality;
    config_.fb_count = cfg.fb_count;
    config_.grab_mode = CAMERA_GRAB_WHEN_EMPTY;

    esp_err_t err = esp_camera_init(&config_);
    if (err != ESP_OK) {
        DEBUG_PRINTF("[OV2640] Init failed: 0x%x\n", err);
        return false;
    }

    sensor_ = esp_camera_sensor_get();
    if (!sensor_) {
        DEBUG_PRINTLN("[OV2640] Failed to get sensor!");
        return false;
    }

    // 默认配置
    sensor_->set_brightness(sensor_, 0);     // -2 to 2
    sensor_->set_contrast(sensor_, 0);       // -2 to 2
    sensor_->set_saturation(sensor_, 0);     // -2 to 2
    sensor_->set_whitebal(sensor_, 1);       // auto white balance
    sensor_->set_awb_gain(sensor_, 1);       // auto WB gain
    sensor_->set_exposure_ctrl(sensor_, 1);  // auto exposure
    sensor_->set_gain_ctrl(sensor_, 1);      // auto gain

    initialized_ = true;
    DEBUG_PRINTLN("[OV2640] Initialized.");
    return true;
}

camera_fb_t* OV2640Camera::captureFrame() {
    if (!initialized_) return nullptr;
    return esp_camera_fb_get();
}

void OV2640Camera::releaseFrame(camera_fb_t* fb) {
    if (fb) esp_camera_fb_return(fb);
}

bool OV2640Camera::takePhoto(const char* path) {
    camera_fb_t* fb = captureFrame();
    if (!fb) {
        DEBUG_PRINTLN("[OV2640] Capture failed!");
        return false;
    }
    // Save to filesystem (SD/SPIFFS)
    DEBUG_PRINTF("[OV2640] Captured: %zu bytes -> %s\n", fb->len, path);
    releaseFrame(fb);
    return true;
}

void OV2640Camera::setFrameSize(framesize_t size) {
    if (sensor_) sensor_->set_framesize(sensor_, size);
}

void OV2640Camera::setJpegQuality(int quality) {
    if (sensor_) sensor_->set_quality(sensor_, constrain(quality, 0, 63));
}
