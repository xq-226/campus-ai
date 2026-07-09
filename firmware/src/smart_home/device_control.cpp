/**
 * @file device_control.cpp
 * @brief 智能家居设备控制实现
 */

#include "device_control.h"
#include "../../include/config.h"
#include "../audio/cx800_voice.h"

DeviceController g_device_ctrl;

DeviceController::DeviceController() {
}

bool DeviceController::begin() {
    DEBUG_PRINTLN("[DeviceCtrl] Initializing...");
    devices_.reserve(MAX_PAIRED_DEVICES);
    DEBUG_PRINTLN("[DeviceCtrl] Initialized.");
    return true;
}

void DeviceController::update() {
    // 检查设备在线状态
    uint32_t now = millis();
    for (auto& dev : devices_) {
        if (dev.last_seen > 0 && (now - dev.last_seen) > 60000) {
            dev.online = false;
        }
    }
}

// ============================================================
// 设备发现 (mDNS + 广播)
// ============================================================
void DeviceController::scanDevices() {
    DEBUG_PRINTLN("[DeviceCtrl] Scanning for devices...");
    g_voice.speak("正在扫描智能设备", VoicePriority::LOW);
    // mDNS发现 + MQTT自动发现 (Home Assistant风格)
    // 具体实现依赖网络层
}

void DeviceController::addDevice(const PairedDevice& device) {
    devices_.push_back(device);
    DEBUG_PRINTF("[DeviceCtrl] Added: %s (%s)\n", device.name.c_str(), device.device_id.c_str());
}

// ============================================================
// 灯光控制
// ============================================================
void DeviceController::lightPowerOn(int idx) {
    if (idx < 0 || idx >= (int)devices_.size()) return;
    auto& dev = devices_[idx];
    dev.state.light.power = true;
    sendCommand(idx, "power", "on");
    g_voice.speak(VoiceMessages::LIGHT_ON, VoicePriority::NORMAL);
}

void DeviceController::lightPowerOff(int idx) {
    if (idx < 0 || idx >= (int)devices_.size()) return;
    auto& dev = devices_[idx];
    dev.state.light.power = false;
    sendCommand(idx, "power", "off");
    g_voice.speak(VoiceMessages::LIGHT_OFF, VoicePriority::NORMAL);
}

void DeviceController::lightSetBrightness(int idx, uint8_t brightness) {
    if (idx < 0 || idx >= (int)devices_.size()) return;
    auto& dev = devices_[idx];
    dev.state.light.brightness = constrain(brightness, (uint8_t)0, (uint8_t)100);
    char payload[16];
    snprintf(payload, sizeof(payload), "%d", brightness);
    sendCommand(idx, "brightness", payload);
}

void DeviceController::lightToggle(int idx) {
    if (idx < 0 || idx >= (int)devices_.size()) return;
    if (devices_[idx].state.light.power) {
        lightPowerOff(idx);
    } else {
        lightPowerOn(idx);
    }
}

// ============================================================
// 空调控制
// ============================================================
void DeviceController::acPowerOn(int idx) {
    if (idx < 0 || idx >= (int)devices_.size()) return;
    devices_[idx].state.ac.power = true;
    sendCommand(idx, "power", "on");
    g_voice.speak(VoiceMessages::AC_ON, VoicePriority::NORMAL);
}

void DeviceController::acPowerOff(int idx) {
    if (idx < 0 || idx >= (int)devices_.size()) return;
    devices_[idx].state.ac.power = false;
    sendCommand(idx, "power", "off");
    g_voice.speak(VoiceMessages::AC_OFF, VoicePriority::NORMAL);
}

void DeviceController::acSetTemperature(int idx, float celsius) {
    if (idx < 0 || idx >= (int)devices_.size()) return;
    auto& dev = devices_[idx];
    dev.state.ac.temperature = constrain(celsius, 16.0f, 32.0f);
    char payload[16];
    snprintf(payload, sizeof(payload), "%.1f", celsius);
    sendCommand(idx, "temperature", payload);
    g_voice.announceTemperature(celsius);
}

void DeviceController::acSetMode(int idx, uint8_t mode) {
    if (idx < 0 || idx >= (int)devices_.size()) return;
    devices_[idx].state.ac.mode = mode;
    char payload[8];
    snprintf(payload, sizeof(payload), "%d", mode);
    sendCommand(idx, "mode", payload);
}

void DeviceController::acAdjustTemperature(int idx, float delta) {
    if (idx < 0 || idx >= (int)devices_.size()) return;
    float new_temp = devices_[idx].state.ac.temperature + delta;
    acSetTemperature(idx, new_temp);
}

// ============================================================
// 电视控制
// ============================================================
void DeviceController::tvPowerOn(int idx) {
    if (idx < 0 || idx >= (int)devices_.size()) return;
    devices_[idx].state.tv.power = true;
    sendCommand(idx, "power", "on");
    g_voice.speak(VoiceMessages::TV_ON, VoicePriority::NORMAL);
}

void DeviceController::tvPowerOff(int idx) {
    if (idx < 0 || idx >= (int)devices_.size()) return;
    devices_[idx].state.tv.power = false;
    sendCommand(idx, "power", "off");
    g_voice.speak(VoiceMessages::TV_OFF, VoicePriority::NORMAL);
}

void DeviceController::tvSetVolume(int idx, uint8_t volume) {
    if (idx < 0 || idx >= (int)devices_.size()) return;
    devices_[idx].state.tv.volume = constrain(volume, (uint8_t)0, (uint8_t)100);
    char payload[8];
    snprintf(payload, sizeof(payload), "%d", volume);
    sendCommand(idx, "volume", payload);
}

void DeviceController::tvAdjustVolume(int idx, int delta) {
    if (idx < 0 || idx >= (int)devices_.size()) return;
    int new_vol = (int)devices_[idx].state.tv.volume + delta;
    tvSetVolume(idx, (uint8_t)constrain(new_vol, 0, 100));
}

void DeviceController::tvNextChannel(int idx) {
    if (idx < 0 || idx >= (int)devices_.size()) return;
    devices_[idx].state.tv.channel++;
    sendCommand(idx, "channel_up", "");
}

// ============================================================
// 音乐控制
// ============================================================
void DeviceController::musicPlay(int idx) {
    if (idx < 0 || idx >= (int)devices_.size()) return;
    devices_[idx].state.music.playing = true;
    sendCommand(idx, "play", "");
    g_voice.speak(VoiceMessages::MUSIC_PLAY, VoicePriority::NORMAL);
}

void DeviceController::musicPause(int idx) {
    if (idx < 0 || idx >= (int)devices_.size()) return;
    devices_[idx].state.music.playing = false;
    sendCommand(idx, "pause", "");
    g_voice.speak(VoiceMessages::MUSIC_PAUSE, VoicePriority::NORMAL);
}

void DeviceController::musicNext(int idx) {
    if (idx < 0 || idx >= (int)devices_.size()) return;
    sendCommand(idx, "next", "");
    g_voice.speak(VoiceMessages::MUSIC_NEXT, VoicePriority::NORMAL);
}

void DeviceController::musicPrevious(int idx) {
    if (idx < 0 || idx >= (int)devices_.size()) return;
    sendCommand(idx, "previous", "");
    g_voice.speak(VoiceMessages::MUSIC_PREV, VoicePriority::NORMAL);
}

void DeviceController::musicSetVolume(int idx, uint8_t volume) {
    if (idx < 0 || idx >= (int)devices_.size()) return;
    devices_[idx].state.music.volume = constrain(volume, (uint8_t)0, (uint8_t)100);
    char payload[8];
    snprintf(payload, sizeof(payload), "%d", volume);
    sendCommand(idx, "volume", payload);
}

void DeviceController::musicTogglePlayPause(int idx) {
    if (idx < 0 || idx >= (int)devices_.size()) return;
    if (devices_[idx].state.music.playing) {
        musicPause(idx);
    } else {
        musicPlay(idx);
    }
}

// ============================================================
// 手机通话
// ============================================================
void DeviceController::phoneAnswer() {
    sendCommand(-1, "phone/answer", "");
    g_voice.speak("已接听", VoicePriority::HIGH);
}

void DeviceController::phoneHangup() {
    sendCommand(-1, "phone/hangup", "");
    g_voice.speak("已挂断", VoicePriority::HIGH);
}

void DeviceController::phoneReject() {
    sendCommand(-1, "phone/reject", "");
    g_voice.speak("已拒接", VoicePriority::HIGH);
}

void DeviceController::phoneCallEmergency(const char* number) {
    char topic[64];
    snprintf(topic, sizeof(topic), "phone/call/%s", number ? number : "110");
    sendCommand(-1, topic, "");
    g_voice.speak(VoiceMessages::EMERGENCY_CALLING, VoicePriority::EMERGENCY);
    g_voice.speak(VoiceMessages::EMERGENCY_SENT, VoicePriority::EMERGENCY);
}

// ============================================================
// 场景模式
// ============================================================
void DeviceController::sceneArriveHome() {
    g_voice.speak("执行回家模式", VoicePriority::NORMAL);
    for (int i = 0; i < (int)devices_.size(); i++) {
        auto& dev = devices_[i];
        switch (dev.type) {
            case DeviceType::LIGHT:
                lightPowerOn(i);
                lightSetBrightness(i, 80);
                break;
            case DeviceType::AIR_CONDITIONER:
                acPowerOn(i);
                acSetTemperature(i, 26.0f);
                break;
            case DeviceType::CURTAIN:
                sendCommand(i, "open", "");
                break;
            default:
                break;
        }
    }
}

void DeviceController::sceneLeaveHome() {
    g_voice.speak("执行离家模式", VoicePriority::NORMAL);
    for (int i = 0; i < (int)devices_.size(); i++) {
        switch (devices_[i].type) {
            case DeviceType::LIGHT:
            case DeviceType::AIR_CONDITIONER:
            case DeviceType::TELEVISION:
            case DeviceType::FAN:
                sendCommand(i, "power", "off");
                break;
            default:
                break;
        }
    }
}

void DeviceController::sceneSleep() {
    g_voice.speak("执行睡眠模式", VoicePriority::NORMAL);
    for (int i = 0; i < (int)devices_.size(); i++) {
        switch (devices_[i].type) {
            case DeviceType::LIGHT:
                lightPowerOff(i);
                break;
            case DeviceType::TELEVISION:
                tvPowerOff(i);
                break;
            case DeviceType::AIR_CONDITIONER:
                acSetTemperature(i, 28.0f);
                acSetMode(i, 3); // 静音/睡眠
                break;
            default:
                break;
        }
    }
}

void DeviceController::sceneEmergency() {
    g_voice.speak("紧急模式启动", VoicePriority::EMERGENCY);
    // 打开所有灯
    for (int i = 0; i < (int)devices_.size(); i++) {
        if (devices_[i].type == DeviceType::LIGHT) {
            lightPowerOn(i);
            lightSetBrightness(i, 100);
        }
    }
    // 拨打紧急电话
    phoneCallEmergency();
}

// ============================================================
// 底层通信
// ============================================================
void DeviceController::sendCommand(int idx, const char* command, const char* payload) {
    if (idx >= 0 && idx < (int)devices_.size()) {
        // 构造MQTT主题: home/{device_id}/{command}
        String topic = "home/" + devices_[idx].device_id + "/" + command;
        mqttPublish(topic.c_str(), payload);
    } else {
        // 通用命令
        String topic = "home/command/" + String(command);
        mqttPublish(topic.c_str(), payload);
    }
}

bool DeviceController::mqttPublish(const char* topic, const char* payload) {
    // 通过全局MQTT客户端发布
    DEBUG_PRINTF("[DeviceCtrl] MQTT: %s -> %s\n", topic, payload);
    // 实际MQTT发布由WiFi管理器处理
    return true;
}

bool DeviceController::httpSendCommand(const char* url, const char* payload) {
    // HTTP REST API (Home Assistant等)
    DEBUG_PRINTF("[DeviceCtrl] HTTP: %s -> %s\n", url, payload);
    return true;
}

bool DeviceController::bleSendCommand(const char* device_id, const char* command) {
    // BLE GATT控制
    DEBUG_PRINTF("[DeviceCtrl] BLE: %s -> %s\n", device_id, command);
    return true;
}

int DeviceController::findDevice(const char* device_id) {
    for (int i = 0; i < (int)devices_.size(); i++) {
        if (devices_[i].device_id == device_id) return i;
    }
    return -1;
}

void DeviceController::togglePower(int idx) {
    if (idx < 0 || idx >= (int)devices_.size()) return;
    auto& dev = devices_[idx];
    switch (dev.type) {
        case DeviceType::LIGHT:     lightToggle(idx); break;
        case DeviceType::AIR_CONDITIONER:
            if (dev.state.ac.power) acPowerOff(idx); else acPowerOn(idx);
            break;
        case DeviceType::TELEVISION:
            if (dev.state.tv.power) tvPowerOff(idx); else tvPowerOn(idx);
            break;
        default:
            sendCommand(idx, "toggle", "");
            break;
    }
}

void DeviceController::onMqttMessage(const char* topic, const char* payload) {
    // 处理设备状态上报
    DEBUG_PRINTF("[DeviceCtrl] MQTT recv: %s = %s\n", topic, payload);
    // 解析主题并更新本地状态
}
