/**
 * @file cx800_voice.h
 * @brief CX800 语音合成芯片驱动 (UART控制)
 *
 * CX800 是一款支持中文的语音合成芯片，通过UART接口接收文本指令。
 * 本项目通过CX800实现面向视障人士的语音播报功能：
 *   - 设备状态语音提示 ("当前温度 26 度")
 *   - 菜单导航语音引导
 *   - OCR结果朗读
 *   - 障碍物语音告警
 *   - 系统设置确认
 */

#ifndef CX800_VOICE_H
#define CX800_VOICE_H

#include <Arduino.h>

// ============================================================
// CX800 语音播报优先级
// ============================================================
enum class VoicePriority {
    LOW = 0,        // 普通状态提示
    NORMAL,         // 常规播报
    HIGH,           // 重要提示
    EMERGENCY,      // 紧急告警 (打断当前播报)
};

// ============================================================
// 预定义语音消息
// ============================================================
namespace VoiceMessages {
    // 系统消息
    const char* BOOT_COMPLETE     = "系统启动完成，智能旋钮已就绪";
    const char* WIFI_CONNECTED    = "WiFi已连接";
    const char* WIFI_DISCONNECTED = "WiFi已断开";
    const char* BATTERY_LOW       = "电量不足，请充电";
    const char* CHARGING          = "正在充电";
    const char* SETTINGS_SAVED    = "设置已保存";

    // 触觉模式
    const char* MODE_DETENTS      = "档位模式";
    const char* MODE_DAMPING      = "阻尼模式";
    const char* MODE_FREE         = "自由模式";
    const char* MODE_SPRING       = "弹簧模式";

    // 智能家居
    const char* LIGHT_ON          = "灯光已打开";
    const char* LIGHT_OFF         = "灯光已关闭";
    const char* AC_ON             = "空调已打开";
    const char* AC_OFF            = "空调已关闭";
    const char* TV_ON             = "电视已打开";
    const char* TV_OFF            = "电视已关闭";
    const char* MUSIC_PLAY        = "开始播放音乐";
    const char* MUSIC_PAUSE       = "暂停";
    const char* MUSIC_NEXT        = "下一首";
    const char* MUSIC_PREV        = "上一首";

    // 摄像头
    const char* CAMERA_START      = "开始文字识别";
    const char* CAMERA_DONE       = "识别完成";
    const char* OBSTACLE_LEFT     = "左侧有障碍物";
    const char* OBSTACLE_RIGHT    = "右侧有障碍物";
    const char* OBSTACLE_FRONT    = "前方有障碍物";
    const char* NO_OBSTACLE       = "前方安全";

    // 紧急
    const char* EMERGENCY_CALLING = "正在拨打紧急电话";
    const char* EMERGENCY_SENT    = "紧急求助已发送";
}

// ============================================================
// CX800 驱动类
// ============================================================
class CX800Voice {
public:
    CX800Voice(HardwareSerial& serial, int busy_pin = -1);

    /**
     * @brief 初始化语音芯片
     */
    bool begin();

    /**
     * @brief 播报文本 (非阻塞, 自动加入队列)
     * @param text 要播报的文本 (支持中文)
     * @param priority 优先级 (EMERGENCY会打断当前播报)
     */
    void speak(const char* text, VoicePriority priority = VoicePriority::NORMAL);

    /**
     * @brief 播报格式化文本
     */
    void speakf(VoicePriority priority, const char* fmt, ...);

    /**
     * @brief 立即播报 (阻塞当前播报)
     */
    void speakNow(const char* text);

    /**
     * @brief 停止当前播报
     */
    void stop();

    /**
     * @brief 设置音量 (0~15)
     */
    void setVolume(uint8_t volume);

    /**
     * @brief 设置语速 (-3 ~ +3, 0=正常)
     */
    void setSpeed(int8_t speed);

    /**
     * @brief 是否正在播放
     */
    bool isSpeaking() const;

    /**
     * @brief 轮询更新 (主循环中调用)
     */
    void update();

    /**
     * @brief 播报当前温度
     */
    void announceTemperature(float celsius);

    /**
     * @brief 播报当前设备模式
     */
    void announceMode(int mode_id);

    /**
     * @brief 播报档位位置
     */
    void announceDetentPosition(int position, int total);

private:
    HardwareSerial& serial_;
    int busy_pin_;

    // 消息队列
    static const int QUEUE_SIZE = 16;
    struct Message {
        char text[128];
        VoicePriority priority;
    };
    Message queue_[QUEUE_SIZE];
    int queue_head_;
    int queue_tail_;
    int queue_count_;

    uint8_t volume_;
    int8_t speed_;
    bool initialized_;
    uint32_t last_send_ms_;
    bool waiting_busy_;

    /**
     * @brief 发送文本到CX800 (UART)
     */
    void sendText(const char* text);

    /**
     * @brief 发送控制命令
     */
    void sendCommand(uint8_t cmd, uint8_t param);

    /**
     * @brief 从队列取出一条消息发送
     */
    void processQueue();

    /**
     * @brief 入队
     */
    bool enqueue(const char* text, VoicePriority priority);
};

// 全局单例
extern CX800Voice g_voice;

#endif // CX800_VOICE_H
