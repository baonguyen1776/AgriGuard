#pragma once

#include <atomic>
#include <stddef.h>
#include <stdint.h>

#include <freertos/FreeRTOS.h>
#include <freertos/queue.h>
#include <freertos/task.h>

// The network worker owns Wi-Fi, TLS and MQTT. update() only dispatches copied
// inbound packets on the app thread, so reconnects cannot stall sensor/control work.
// App-lifetime service: global AgriGuardApp owns it; call begin() once, do not
// destroy/move the service while its network task is running.
class MqttService {
public:
    using MessageHandler = void (*)(const char* topic, const uint8_t* payload, size_t length, void* ctx);

    MqttService() = default;
    MqttService(const MqttService&) = delete;
    MqttService& operator=(const MqttService&) = delete;

    void begin(MessageHandler handler = nullptr, void* context = nullptr);
    void update(uint32_t nowMs);
    // True means accepted into the bounded queue, not broker delivery/QoS1 ACK.
    bool publishJson(const char* topic, const char* jsonPayload);
    bool isConnected() const { return connected_.load(); }

private:
    static constexpr size_t kTopicSize = 128;
    static constexpr size_t kPayloadSize = 256;
    static constexpr uint32_t kPacketMaxAgeMs = 5000;
    struct Packet {
        char topic[kTopicSize];
        uint8_t payload[kPayloadSize];
        uint16_t length;
        uint32_t queuedAt;
        uint32_t generation;
    };

    static void runWorker(void* context);
    void networkLoop();
    void discardPending();
    void markDisconnected();

    MessageHandler handler_ = nullptr;
    void* context_ = nullptr;
    std::atomic<bool> connected_{false};
    std::atomic<uint32_t> generation_{0};
    QueueHandle_t outgoing_ = nullptr;
    QueueHandle_t incoming_ = nullptr;
    TaskHandle_t worker_ = nullptr;
};
