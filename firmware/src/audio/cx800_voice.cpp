/**
 * @file cx800_voice.cpp
 * @brief CX800 语音芯片驱动实现
 */

#include "cx800_voice.h"
#include "../../include/config.h"

// CX800 UART帧格式
#define CX800_FRAME_HEAD    0xFD
#define CX800_FRAME_END     0x00
#define CX800_CMD_PLAY      0x01
#define CX800_CMD_STOP      0x02
#define CX800_CMD_VOLUME    0x03
#define CX800_CMD_SPEED     0x04
#define CX800_CMD_PAUSE     0x05
#define CX800_CMD_RESUME    0x06

CX800Voice g_voice(Serial1, PIN_CX800_BUSY);

CX800Voice::CX800Voice(HardwareSerial& serial, int busy_pin)
    : serial_(serial)
    , busy_pin_(busy_pin)
    , queue_head_(0)
    , queue_tail_(0)
    , queue_count_(0)
    , volume_(CX800_VOLUME_DEFAULT)
    , speed_(VOICE_SPEED_DEFAULT)
    , initialized_(false)
    , last_send_ms_(0)
    , waiting_busy_(false)
{
}

bool CX800Voice::begin() {
    DEBUG_PRINTLN("[CX800] Initializing...");

    serial_.begin(115200, SERIAL_8N1, PIN_CX800_RX, PIN_CX800_TX);

    if (busy_pin_ >= 0) {
        pinMode(busy_pin_, INPUT);
    }

    // 发送初始化命令 (唤醒芯片)
    delay(100);
    setVolume(volume_);
    setSpeed(speed_);

    initialized_ = true;
    DEBUG_PRINTLN("[CX800] Initialized successfully.");
    return true;
}

void CX800Voice::speak(const char* text, VoicePriority priority) {
    if (!initialized_ || text == nullptr || strlen(text) == 0) return;

    // EMERGENCY优先级: 清空队列并直接播报
    if (priority == VoicePriority::EMERGENCY) {
        stop();
        speakNow(text);
        return;
    }

    // 尝试入队
    if (!enqueue(text, priority)) {
        DEBUG_PRINTLN("[CX800] WARNING: Voice queue full, dropping message.");
    }
}

void CX800Voice::speakf(VoicePriority priority, const char* fmt, ...) {
    char buf[128];
    va_list args;
    va_start(args, fmt);
    vsnprintf(buf, sizeof(buf), fmt, args);
    va_end(args);
    speak(buf, priority);
}

void CX800Voice::speakNow(const char* text) {
    if (!initialized_) return;
    sendText(text);
}

void CX800Voice::stop() {
    sendCommand(CX800_CMD_STOP, 0);
    waiting_busy_ = false;
}

void CX800Voice::setVolume(uint8_t volume) {
    volume_ = constrain(volume, (uint8_t)0, (uint8_t)15);
    sendCommand(CX800_CMD_VOLUME, volume_);
}

void CX800Voice::setSpeed(int8_t speed) {
    speed_ = constrain(speed, (int8_t)-3, (int8_t)3);
    sendCommand(CX800_CMD_SPEED, (uint8_t)(speed_ + 3));
}

bool CX800Voice::isSpeaking() const {
    if (busy_pin_ >= 0) {
        return digitalRead(busy_pin_) == LOW; // CX800 busy=low
    }
    return waiting_busy_;
}

void CX800Voice::update() {
    if (!initialized_) return;

    // 检查是否可以播放下一条
    if (waiting_busy_ && !isSpeaking()) {
        waiting_busy_ = false;
    }

    if (!waiting_busy_ && queue_count_ > 0) {
        processQueue();
    }
}

void CX800Voice::sendText(const char* text) {
    // CX800 文本播报帧格式 (简化版):
    // FD [length_hi] [length_lo] [cmd=01] [text_bytes...] 00
    size_t len = strlen(text);
    if (len > 200) len = 200; // 最大文本长度

    uint8_t frame[256];
    int pos = 0;

    frame[pos++] = CX800_FRAME_HEAD;
    frame[pos++] = (len + 1) >> 8;   // 长度高字节
    frame[pos++] = (len + 1) & 0xFF; // 长度低字节
    frame[pos++] = CX800_CMD_PLAY;

    // 文本内容 (GB2312/UTF-8)
    memcpy(frame + pos, text, len);
    pos += len;

    frame[pos++] = CX800_FRAME_END;

    serial_.write(frame, pos);
    waiting_busy_ = true;
    last_send_ms_ = millis();

    DEBUG_PRINTF("[CX800] Speaking: %s\n", text);
}

void CX800Voice::sendCommand(uint8_t cmd, uint8_t param) {
    uint8_t frame[] = {
        CX800_FRAME_HEAD,
        0x00, 0x02,     // 长度=2
        cmd,
        param,
        CX800_FRAME_END
    };
    serial_.write(frame, sizeof(frame));
}

bool CX800Voice::enqueue(const char* text, VoicePriority priority) {
    if (queue_count_ >= QUEUE_SIZE) {
        // 尝试移除最低优先级的消息
        return false;
    }

    Message& msg = queue_[queue_tail_];
    strncpy(msg.text, text, sizeof(msg.text) - 1);
    msg.text[sizeof(msg.text) - 1] = '\0';
    msg.priority = priority;

    queue_tail_ = (queue_tail_ + 1) % QUEUE_SIZE;
    queue_count_++;
    return true;
}

void CX800Voice::processQueue() {
    if (queue_count_ == 0) return;

    Message& msg = queue_[queue_head_];
    sendText(msg.text);
    queue_head_ = (queue_head_ + 1) % QUEUE_SIZE;
    queue_count_--;
}

void CX800Voice::announceTemperature(float celsius) {
    speakf(VoicePriority::NORMAL, "当前温度 %.1f 度", celsius);
}

void CX800Voice::announceMode(int mode_id) {
    const char* names[] = {
        "自由模式", "档位模式", "阻尼模式", "弹簧模式", "菜单模式"
    };
    int num = sizeof(names) / sizeof(names[0]);
    if (mode_id >= 0 && mode_id < num) {
        speak(names[mode_id], VoicePriority::LOW);
    }
}

void CX800Voice::announceDetentPosition(int position, int total) {
    speakf(VoicePriority::LOW, "第 %d 项，共 %d 项", position + 1, total);
}
