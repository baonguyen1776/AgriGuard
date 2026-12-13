#pragma once

#include <stddef.h>
#include <stdint.h>
#include <atomic>

#include "AppConfig.h"
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "mqtt_client.h"

class Print;

// [Dùng chung - Bảo & Kiệt thống nhất theo docs/mqtt-contract.md]
// Trách nhiệm duy nhất (SRP): Duy trì kết nối Wi-Fi + MQTT Broker, gửi payload JSON
// và chuyển tiếp gói lệnh nhận được về bộ điều phối.
class MqttService {
public:
    using MessageHandler = void (*)(const char* topic, const uint8_t* payload, size_t length, void* ctx);

    explicit MqttService(Print& log) : log_(log) {}
    void begin(MessageHandler handler = nullptr, void* context = nullptr);
    void update(uint32_t nowMs);
    bool publishJson(const char* topic, const char* jsonPayload);
    bool isConnected() const { return connected_.load(); }
    uint32_t connectionGeneration() const { return generation_.load(); }
    uint64_t unixTimeMs() const;

private:
    struct Message {
        char topic[AppConfig::Mqtt::kMaxTopicBytes];
        uint8_t payload[AppConfig::Mqtt::kMaxPayloadBytes + 1];
        size_t length;
        uint32_t generation;
        uint32_t queuedAtMs;
    };
    static void onEvent(void* context, esp_event_base_t base, int32_t id, void* data);
    static void transmitTask(void* context);
    void handleEvent(esp_mqtt_event_handle_t event);
    void receiveFragment(esp_mqtt_event_handle_t event);
    void queueIncoming();

    Print& log_;
    MessageHandler handler_ = nullptr;
    void* context_ = nullptr;
    esp_mqtt_client_handle_t client_ = nullptr;
    QueueHandle_t incomingQueue_ = nullptr;
    QueueHandle_t outgoingQueue_ = nullptr;
    std::atomic<bool> connected_{false};
    std::atomic<uint32_t> generation_{0};
    int subscriptionId_ = -1;
    Message incoming_{}; // Chỉ MQTT task ghi; loop chỉ đọc bản sao từ FreeRTOS queue.
    size_t fragmentBytes_ = 0;
    size_t expectedBytes_ = 0;
    bool receiving_ = false;
};
