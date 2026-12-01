#pragma once

#include <stddef.h>
#include <stdint.h>

// [Dùng chung - Bảo & Kiệt thống nhất theo docs/mqtt-contract.md]
// Trách nhiệm duy nhất (SRP): Duy trì kết nối Wi-Fi + MQTT Broker, gửi payload JSON
// và chuyển tiếp gói lệnh nhận được về bộ điều phối.
class MqttService {
public:
    using MessageHandler = void (*)(const char* topic, const uint8_t* payload, size_t length, void* ctx);

    void begin(MessageHandler handler = nullptr, void* context = nullptr);
    void update(uint32_t nowMs);
    bool publishJson(const char* topic, const char* jsonPayload);
    bool isConnected() const { return connected_; }

private:
    MessageHandler handler_ = nullptr;
    void* context_ = nullptr;
    bool connected_ = false;
};
