/**
 * @file wifi_manager.h
 * @brief WiFi + MQTT + BLE 通信管理器
 *
 * WiFi: 智能家居MQTT通信 / 云端OCR API / OTA更新
 * BLE: 手机配对 / 通话控制 / 近距离设备发现
 */

#ifndef WIFI_MANAGER_H
#define WIFI_MANAGER_H

#include <Arduino.h>
#include <WiFi.h>
#include <PubSubClient.h>
#include <BLEDevice.h>

class WiFiManager {
public:
    WiFiManager();

    /**
     * @brief 初始化WiFi和MQTT
     */
    bool begin(const char* ssid = nullptr, const char* password = nullptr);

    /**
     * @brief 主循环处理
     */
    void update();

    /**
     * @brief 连接WiFi
     */
    bool connectWiFi(const char* ssid, const char* password);

    /**
     * @brief 断开WiFi
     */
    void disconnectWiFi();

    /**
     * @brief WiFi连接状态
     */
    bool isWiFiConnected() const { return wifi_connected_; }

    /**
     * @brief MQTT连接状态
     */
    bool isMqttConnected() const { return mqtt_connected_; }

    /**
     * @brief 发布MQTT消息
     */
    bool mqttPublish(const char* topic, const char* payload);

    /**
     * @brief 订阅MQTT主题
     */
    bool mqttSubscribe(const char* topic);

    /**
     * @brief 设置MQTT回调
     */
    void setMqttCallback(void (*callback)(const char* topic, const char* payload));

    /**
     * @brief HTTP GET请求
     */
    String httpGet(const char* url);

    /**
     * @brief HTTP POST请求
     */
    String httpPost(const char* url, const char* body, const char* contentType = "application/json");

    /**
     * @brief 获取IP地址
     */
    String getIP() const;

    /**
     * @brief 获取信号强度 (dBm)
     */
    int getRSSI() const;

    // ===== BLE =====
    /**
     * @brief 初始化BLE (手机配对/通话控制)
     */
    bool beginBLE(const char* device_name = "SmartKnob");

    /**
     * @brief BLE发送通知
     */
    void bleNotify(const uint8_t* data, size_t len);

    /**
     * @brief BLE是否已连接
     */
    bool isBLEConnected() const { return ble_connected_; }

private:
    bool wifi_connected_ = false;
    bool mqtt_connected_ = false;
    bool ble_connected_ = false;

    WiFiClient wifi_client_;
    PubSubClient* mqtt_client_ = nullptr;

    String ssid_;
    String password_;
    String mqtt_broker_;
    int mqtt_port_ = 1883;

    uint32_t last_reconnect_attempt_ = 0;

    /**
     * @brief 尝试重连MQTT
     */
    void reconnectMqtt();

    /**
     * @brief 尝试重连WiFi
     */
    void reconnectWiFi();
};

extern WiFiManager g_wifi;

#endif // WIFI_MANAGER_H
