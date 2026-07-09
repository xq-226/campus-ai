/**
 * @file ui_manager.cpp
 * @brief LVGL UI管理器实现
 */

#include "ui_manager.h"
#include "../../include/config.h"

UIManager g_ui;

// 显示屏缓冲区
static lv_disp_draw_buf_t draw_buf;
static lv_color_t buf1[LCD_BUF_SIZE];
static lv_color_t buf2[LCD_BUF_SIZE];

// 显示驱动回调
static void lcd_flush_cb(lv_disp_drv_t* disp, const lv_area_t* area, lv_color_t* color_p) {
    // TFT_eSPI 或直接SPI驱动写屏
    // tft.pushImageDMA(area->x1, area->y1,
    //     area->x2 - area->x1 + 1, area->y2 - area->y1 + 1, (uint16_t*)color_p);
    lv_disp_flush_ready(disp);
}

UIManager::UIManager() {
}

bool UIManager::begin() {
    DEBUG_PRINTLN("[UI] Initializing LVGL...");

    lv_init();

    // 初始化显示缓冲区
    lv_disp_draw_buf_init(&draw_buf, buf1, buf2, LCD_BUF_SIZE);

    // 显示驱动
    static lv_disp_drv_t disp_drv;
    lv_disp_drv_init(&disp_drv);
    disp_drv.hor_res = LCD_WIDTH;
    disp_drv.ver_res = LCD_HEIGHT;
    disp_drv.flush_cb = lcd_flush_cb;
    disp_drv.draw_buf = &draw_buf;
    lv_disp_drv_register(&disp_drv);

    // 创建默认屏幕
    screen_ = lv_scr_act();
    applyTheme();

    // 创建初始页面
    createHomePage();

    DEBUG_PRINTLN("[UI] LVGL initialized.");
    return true;
}

void UIManager::update() {
    lv_timer_handler();  // LVGL定时器
    lv_task_handler();    // LVGL任务处理
}

void UIManager::switchPage(UIPage page) {
    // 清除内容区域
    if (content_area_) {
        lv_obj_del(content_area_);
    }

    current_page_ = page;

    switch (page) {
        case UIPage::HOME:           createHomePage(); break;
        case UIPage::DEVICE_CONTROL: createDeviceControlPage(); break;
        case UIPage::MUSIC_PLAYER:   createMusicPlayerPage(); break;
        case UIPage::SETTINGS:        createSettingsPage(); break;
        case UIPage::EMERGENCY:       createEmergencyPage(); break;
        default: break;
    }
}

void UIManager::updateStatusBar(int battery, bool wifi, const char* time_str) {
    if (battery_label_) {
        lv_label_set_text_fmt(battery_label_, "%d%%", battery);
    }
    if (wifi_icon_) {
        lv_obj_set_style_bg_color(wifi_icon_,
            wifi ? lv_color_hex(0x00FF00) : lv_color_hex(0xFF0000), 0);
    }
    if (time_label_) {
        lv_label_set_text(time_label_, time_str ? time_str : "");
    }
}

void UIManager::showNotification(const char* message, uint32_t duration_ms) {
    lv_obj_t* notify = lv_label_create(lv_scr_act());
    lv_label_set_text(notify, message);
    lv_obj_align(notify, LV_ALIGN_TOP_MID, 0, 40);
    lv_obj_set_style_bg_color(notify, lv_color_hex(0x333333), 0);
    lv_obj_set_style_text_color(notify, lv_color_hex(0xFFFFFF), 0);

    // 自动消失 (简化: 延时后删除)
    (void)duration_ms;
}

void UIManager::setSelectedDevice(int index, int total) {
    // 更新设备列表高亮
    (void)index; (void)total;
}

void UIManager::showText(const char* text) {
    lv_obj_t* text_area = lv_textarea_create(content_area_ ? content_area_ : lv_scr_act());
    lv_textarea_set_text(text_area, text);
    lv_obj_set_size(text_area, LCD_WIDTH - 20, LCD_HEIGHT - 80);
    lv_obj_align(text_area, LV_ALIGN_CENTER, 0, 0);
    if (high_contrast_) {
        lv_obj_set_style_bg_color(text_area, lv_color_hex(0x000000), 0);
        lv_obj_set_style_text_color(text_area, lv_color_hex(0xFFFF00), 0);
    }
}

void UIManager::setHighContrast(bool enabled) {
    high_contrast_ = enabled;
    applyTheme();
}

void UIManager::setBrightness(uint8_t brightness) {
    brightness_ = brightness;
    // PWM控制背光
    analogWrite(PIN_LCD_BL, brightness);
}

void UIManager::createHomePage() {
    content_area_ = lv_obj_create(screen_);
    lv_obj_set_size(content_area_, LCD_WIDTH, LCD_HEIGHT - 40);
    lv_obj_align(content_area_, LV_ALIGN_TOP_MID, 0, 40);

    // 大字号标题 (面向视障用户)
    lv_obj_t* title = lv_label_create(content_area_);
    lv_label_set_text(title, "智能旋钮");
    lv_obj_set_style_text_font(title, &lv_font_montserrat_24, 0);
    lv_obj_align(title, LV_ALIGN_TOP_MID, 0, 20);

    // 状态标签
    lv_obj_t* status = lv_label_create(content_area_);
    lv_label_set_text(status, "就绪");
    lv_obj_align(status, LV_ALIGN_CENTER, 0, 0);

    // 电池/WiFi/时间状态栏
    status_bar_ = lv_obj_create(screen_);
    lv_obj_set_size(status_bar_, LCD_WIDTH, 35);
    lv_obj_align(status_bar_, LV_ALIGN_TOP_MID, 0, 0);

    battery_label_ = lv_label_create(status_bar_);
    lv_label_set_text(battery_label_, "100%");
    lv_obj_align(battery_label_, LV_ALIGN_RIGHT_MID, -10, 0);

    wifi_icon_ = lv_obj_create(status_bar_);
    lv_obj_set_size(wifi_icon_, 16, 16);
    lv_obj_align(wifi_icon_, LV_ALIGN_LEFT_MID, 10, 0);

    time_label_ = lv_label_create(status_bar_);
    lv_label_set_text(time_label_, "12:00");
    lv_obj_align(time_label_, LV_ALIGN_CENTER, 0, 0);
}

void UIManager::createDeviceControlPage() {
    content_area_ = lv_obj_create(screen_);
    lv_obj_set_size(content_area_, LCD_WIDTH, LCD_HEIGHT - 40);
    lv_obj_align(content_area_, LV_ALIGN_TOP_MID, 0, 40);

    lv_obj_t* title = lv_label_create(content_area_);
    lv_label_set_text(title, "设备控制");
    lv_obj_set_style_text_font(title, &lv_font_montserrat_20, 0);
    lv_obj_align(title, LV_ALIGN_TOP_MID, 0, 10);

    // 设备列表 (简化: 文本占位)
    lv_obj_t* list = lv_label_create(content_area_);
    lv_label_set_text(list, "灯光 [开/关]\n空调 [26°C]\n电视 [待机]\n音乐 [未播放]");
    lv_obj_align(list, LV_ALIGN_CENTER, 0, 0);
}

void UIManager::createMusicPlayerPage() {
    content_area_ = lv_obj_create(screen_);
    lv_obj_set_size(content_area_, LCD_WIDTH, LCD_HEIGHT - 40);
    lv_obj_align(content_area_, LV_ALIGN_TOP_MID, 0, 40);
    (void)content_area_;
}

void UIManager::createSettingsPage() {
    content_area_ = lv_obj_create(screen_);
    lv_obj_set_size(content_area_, LCD_WIDTH, LCD_HEIGHT - 40);
    lv_obj_align(content_area_, LV_ALIGN_TOP_MID, 0, 40);
    (void)content_area_;
}

void UIManager::createEmergencyPage() {
    content_area_ = lv_obj_create(screen_);
    lv_obj_set_size(content_area_, LCD_WIDTH, LCD_HEIGHT - 40);
    lv_obj_align(content_area_, LV_ALIGN_TOP_MID, 0, 40);

    lv_obj_t* alert = lv_label_create(content_area_);
    lv_label_set_text(alert, "!! 紧急模式 !!");
    lv_obj_set_style_text_color(alert, lv_color_hex(0xFF0000), 0);
    lv_obj_set_style_text_font(alert, &lv_font_montserrat_28, 0);
    lv_obj_align(alert, LV_ALIGN_CENTER, 0, -20);

    lv_obj_t* info = lv_label_create(content_area_);
    lv_label_set_text(info, "长按确认键拨打紧急电话\n旋转取消");
    lv_obj_align(info, LV_ALIGN_CENTER, 0, 30);
}

void UIManager::applyTheme() {
    if (high_contrast_) {
        // 高对比度主题: 黑底黄字/白字
        lv_style_t style;
        lv_style_init(&style);
        lv_style_set_bg_color(&style, lv_color_hex(0x000000));
        lv_style_set_text_color(&style, lv_color_hex(0xFFFFFF));
        lv_obj_add_style(screen_, &style, 0);
    }
}
