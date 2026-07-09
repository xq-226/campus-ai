/**
 * @file wifi_manager.cpp
 * @brief WiFi/MQTT/BLE 通信管理器实现
 */

#include "wifi_manager.h"
#include "../../include/config.h"
#include "../audio/cx800_voice.h"

WiFiManager g_wifi;

WiFiManager::WiFiManager()
    : ssid_(WIFI_SSID_DEFAULT)
    , password_(WIFI_PASS_DEFAULT)
    , mqtt_broker_(MQTT_BROKER_DEFAULT)
    , mqtt_port_(MQTT_PORT_DEFAULT)
{
}

bool WiFiManager::begin(const char* ssid, const char* password) {
    DEBUG_PRINTLN("[WiFi] Initializing...");

    if (ssid) ssid_ = ssid;
    if (password) password_ = password;

    mqtt_client_ = new PubSubClient(wifi_client_);
    mqtt_client_->setServer(mqtt_broker_.c_str(), mqtt_port_);

    // 尝试连接WiFi
    if (connectWiFi(ssid_.c_str(), password_.c_str())) {
        DEBUG_PRINTLN("[WiFi] Connected successfully.");
    } else {
        DEBUG_PRINTLN("[WiFi] WiFi not available, running in offline mode.");
    }

    // 初始化BLE
    beginBLE();

    return true;
}

void WiFiManager::update() {
    if (wifi_connected_) {
        if (!mqtt_client_->connected()) {
            reconnectMqtt();
        }
        if (mqtt_connected_) {
            mqtt_client_->loop();
        }
    } else {
        // 定期尝试重连
        reconnectWiFi();
    }
}

bool WiFiManager::connectWiFi(const char* ssid, const char* password) {
    DEBUG_PRINTF("[WiFi] Connecting to %s...\n", ssid);
    WiFi.mode(WIFI_STA);
    WiFi.begin(ssid, password);

    // 等待连接 (最多10秒)
    int attempts = 0;
    while (WiFi.status() != WL_CONNECTED && attempts < 50) {
        delay(200);
        attempts++;
    }

    if (WiFi.status() == WL_CONNECTED) {
        wifi_connected_ = true;
        DEBUG_PRINTF("[WiFi] Connected! IP: %s\n", WiFi.localIP().toString().c_str());
        g_voice.speak(VoiceMessages::WIFI_CONNECTED, VoicePriority::NORMAL);
        reconnectMqtt();
        return true;
    }

    DEBUG_PRINTLN("[WiFi] Connection failed.");
    return false;
}

void WiFiManager::disconnectWiFi() {
    if (mqtt_client_) mqtt_client_->disconnect();
    WiFi.disconnect(true);
    wifi_connected_ = false;
    mqtt_connected_ = false;
}

void WiFiManager::reconnectWiFi() {
    uint32_t now = millis();
    if (now - last_reconnect_attempt_ < 30000) return; // 30秒重试间隔
    last_reconnect_attempt_ = now;
    connectWiFi(ssid_.c_str(), password_.c_str());
}

void WiFiManager::reconnectMqtt() {
    if (!wifi_connected_ || mqtt_client_ == nullptr) return;

    String client_id = "SmartKnob_" + String(random(0xffff), HEX);
    if (mqtt_client_->connect(client_id.c_str())) {
        mqtt_connected_ = true;
        DEBUG_PRINTLN("[MQTT] Connected.");
    }
}

bool WiFiManager::mqttPublish(const char* topic, const char* payload) {
    if (!mqtt_connected_) return false;
    return mqtt_client_->publish(topic, payload);
}

bool WiFiManager::mqttSubscribe(const char* topic) {
    if (!mqtt_connected_) return false;
    return mqtt_client_->subscribe(topic);
}

void WiFiManager::setMqttCallback(void (*callback)(const char*, const char*)) {
    if (mqtt_client_) mqtt_client_->setCallback(callback);
}

String WiFiManager::httpGet(const char* url) {
    // HTTPClient http;
    // http.begin(url);
    // int code = http.GET();
    // return code == 200 ? http.getString() : "";
    DEBUG_PRINTF("[WiFi] HTTP GET: %s\n", url);
    return "";
}

String WiFiManager::httpPost(const char* url, const char* body, const char* contentType) {
    DEBUG_PRINTF("[WiFi] HTTP POST: %s\n", url);
    return "";
}

String WiFiManager::getIP() const {
    return wifi_connected_ ? WiFi.localIP().toString() : "0.0.0.0";
}

int WiFiManager::getRSSI() const {
    return wifi_connected_ ? WiFi.RSSI() : -100;
}

bool WiFiManager::beginBLE(const char* device_name) {
    DEBUG_PRINTLN("[BLE] Initializing...");
    BLEDevice::init(device_name);
    // BLEServer* server = BLEDevice::createServer();
    // BLEService* service = server->createService(SERVICE_UUID);
    // BLECharacteristic* characteristic = service->createCharacteristic(...);
    // service->start();
    // BLEAdvertising* advertising = BLEDevice::getAdvertising();
    // advertising->start();
    DEBUG_PRINTLN("[BLE] Started.");
    return true;
}

void WiFiManager::bleNotify(const uint8_t* data, size_t len) {
    if (!ble_connected_) return;
    // characteristic->setValue(data, len);
    // characteristic->notify();
    (void)data; (void)len;
}
