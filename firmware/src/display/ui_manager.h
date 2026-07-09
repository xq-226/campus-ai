/**
 * @file ui_manager.h
 * @brief 显示屏UI管理器 (基于LVGL)
 *
 * 面向视障人士的UI设计原则:
 *   - 高对比度配色 (适合弱视用户)
 *   - 大字号文字
 *   - 纯语音导航作为主要交互方式
 *   - 触觉反馈配合视觉提示
 */

#ifndef UI_MANAGER_H
#define UI_MANAGER_H

#include <Arduino.h>
#include <lvgl.h>

// UI 页面枚举
enum class UIPage {
    HOME = 0,           // 主页 (时间/状态)
    DEVICE_CONTROL,     // 设备控制 (灯光/空调/电视)
    MUSIC_PLAYER,       // 音乐播放器
    CAMERA_VIEW,        // 摄像头预览
    SETTINGS,           // 设置
    EMERGENCY,          // 紧急页面
};

class UIManager {
public:
    UIManager();

    /**
     * @brief 初始化LVGL和显示屏
     */
    bool begin();

    /**
     * @brief 更新UI (在主循环中调用)
     */
    void update();

    /**
     * @brief 切换页面
     */
    void switchPage(UIPage page);

    /**
     * @brief 获取当前页面
     */
    UIPage getCurrentPage() const { return current_page_; }

    /**
     * @brief 更新状态栏 (电池/信号/时间)
     */
    void updateStatusBar(int battery, bool wifi, const char* time_str);

    /**
     * @brief 显示通知消息
     */
    void showNotification(const char* message, uint32_t duration_ms = 3000);

    /**
     * @brief 更新设备控制页面的当前选中设备
     */
    void setSelectedDevice(int index, int total);

    /**
     * @brief 显示文字 (用于OCR结果等)
     */
    void showText(const char* text);

    /**
     * @brief 高对比度模式切换
     */
    void setHighContrast(bool enabled);

    /**
     * @brief 设置显示亮度 (0~255)
     */
    void setBrightness(uint8_t brightness);

private:
    UIPage current_page_ = UIPage::HOME;
    lv_obj_t* screen_ = nullptr;
    lv_obj_t* status_bar_ = nullptr;
    lv_obj_t* content_area_ = nullptr;
    lv_obj_t* battery_label_ = nullptr;
    lv_obj_t* wifi_icon_ = nullptr;
    lv_obj_t* time_label_ = nullptr;

    bool high_contrast_ = true;  // 面向视障用户默认高对比度
    uint8_t brightness_ = 200;

    /**
     * @brief 创建主页
     */
    void createHomePage();

    /**
     * @brief 创建设备控制页
     */
    void createDeviceControlPage();

    /**
     * @brief 创建音乐播放器页
     */
    void createMusicPlayerPage();

    /**
     * @brief 创建设置页
     */
    void createSettingsPage();

    /**
     * @brief 创建紧急页
     */
    void createEmergencyPage();

    /**
     * @brief 应用高对比度主题
     */
    void applyTheme();
};

extern UIManager g_ui;

#endif // UI_MANAGER_H
