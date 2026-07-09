/**
 * @file device_control.h
 * @brief 多设备联动控制系统
 *
 * 支持通过旋钮操控或语音指令两种方式，实现对智能家居设备：
 *   - 灯光 (开/关/亮度/色温)
 *   - 空调 (开/关/温度/模式)
 *   - 电视 (开/关/音量/频道)
 *   - 音乐播放 (播放/暂停/切歌/音量)
 *   - 手机通话 (接听/挂断/拒接)
 *   - 紧急呼叫 (一键SOS)
 *
 * 通信协议: MQTT + HTTP REST API + Bluetooth HID
 */

#ifndef DEVICE_CONTROL_H
#define DEVICE_CONTROL_H

#include <Arduino.h>
#include <vector>

// ============================================================
// 设备类型
// ============================================================
enum class DeviceType {
    LIGHT = 0,          // 灯光
    AIR_CONDITIONER,    // 空调
    TELEVISION,         // 电视
    MUSIC_PLAYER,       // 音乐播放器
    PHONE,              // 手机 (通话控制)
    SMART_PLUG,         // 智能插座
    FAN,                // 风扇
    CURTAIN,            // 窗帘
    DOOR_LOCK,          // 门锁
    UNKNOWN = 99,
};

// ============================================================
// 设备状态
// ============================================================
struct LightState {
    bool power = false;
    uint8_t brightness = 100;   // 0~100
    uint16_t color_temp = 4000; // 2700~6500K
};

struct ACState {
    bool power = false;
    float temperature = 26.0f;  // 16~32°C
    uint8_t mode = 0;           // 0=制冷, 1=制热, 2=送风, 3=除湿
    uint8_t fan_speed = 2;      // 0~3 (自动/低/中/高)
};

struct TVState {
    bool power = false;
    uint8_t volume = 30;        // 0~100
    uint8_t channel = 1;
    uint8_t input_source = 0;   // 0=HDMI1, 1=HDMI2, ...
};

struct MusicState {
    bool playing = false;
    uint8_t volume = 50;
    int track_index = 0;
    const char* track_name = "";
};

// ============================================================
// 设备实例
// ============================================================
struct PairedDevice {
    DeviceType type;
    String name;
    String mqtt_topic;
    String device_id;
    bool online = false;
    uint32_t last_seen = 0;

    union {
        LightState light;
        ACState ac;
        TVState tv;
        MusicState music;
    } state;
};

// ============================================================
// 设备控制器类
// ============================================================
class DeviceController {
public:
    DeviceController();

    /**
     * @brief 初始化控制器
     */
    bool begin();

    /**
     * @brief 主循环 (处理MQTT/HTTP消息)
     */
    void update();

    // ----- 设备发现与配对 -----
    /** @brief 扫描局域网内的智能设备 */
    void scanDevices();

    /** @brief 添加已配对设备 */
    void addDevice(const PairedDevice& device);

    /** @brief 获取设备列表 */
    const std::vector<PairedDevice>& getDevices() const { return devices_; }

    /** @brief 获取设备数量 */
    int getDeviceCount() const { return devices_.size(); }

    // ----- 灯光控制 -----
    void lightPowerOn(int device_index);
    void lightPowerOff(int device_index);
    void lightSetBrightness(int device_index, uint8_t brightness);
    void lightToggle(int device_index);

    // ----- 空调控制 -----
    void acPowerOn(int device_index);
    void acPowerOff(int device_index);
    void acSetTemperature(int device_index, float celsius);
    void acSetMode(int device_index, uint8_t mode);
    void acAdjustTemperature(int device_index, float delta);

    // ----- 电视控制 -----
    void tvPowerOn(int device_index);
    void tvPowerOff(int device_index);
    void tvSetVolume(int device_index, uint8_t volume);
    void tvAdjustVolume(int device_index, int delta);
    void tvNextChannel(int device_index);

    // ----- 音乐控制 -----
    void musicPlay(int device_index);
    void musicPause(int device_index);
    void musicNext(int device_index);
    void musicPrevious(int device_index);
    void musicSetVolume(int device_index, uint8_t volume);
    void musicTogglePlayPause(int device_index);

    // ----- 手机通话控制 -----
    void phoneAnswer();
    void phoneHangup();
    void phoneReject();
    void phoneCallEmergency(const char* number = "110");

    // ----- 通用控制 -----
    void sendCommand(int device_index, const char* command, const char* payload);
    void togglePower(int device_index);

    // ----- 场景模式 -----
    /** @brief 回家模式 (开灯/开空调/开窗帘) */
    void sceneArriveHome();

    /** @brief 离家模式 (关所有设备) */
    void sceneLeaveHome();

    /** @brief 睡眠模式 (关灯/关电视/空调设静音) */
    void sceneSleep();

    /** @brief 紧急模式 */
    void sceneEmergency();

    // ----- MQTT回调 (由WiFi管理器调用) -----
    void onMqttMessage(const char* topic, const char* payload);

private:
    std::vector<PairedDevice> devices_;

    /**
     * @brief 通过MQTT发送控制命令
     */
    bool mqttPublish(const char* topic, const char* payload);

    /**
     * @brief 通过HTTP API发送控制命令 (Home Assistant兼容)
     */
    bool httpSendCommand(const char* url, const char* payload);

    /**
     * @brief 通过BLE发送控制命令
     */
    bool bleSendCommand(const char* device_id, const char* command);

    /**
     * @brief 查找设备索引
     */
    int findDevice(const char* device_id);
};

// 全局单例
extern DeviceController g_device_ctrl;

#endif // DEVICE_CONTROL_H
