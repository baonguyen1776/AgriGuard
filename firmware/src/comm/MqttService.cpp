#include "comm/MqttService.h"

#include <Arduino.h>
#include <PubSubClient.h>
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <string.h>
#include <time.h>

#include "AppConfig.h"
#if defined(AGRIGUARD_VERIFY_CONFIG)
#include "Secrets.example.h"
#elif __has_include("Secrets.h")
#include "Secrets.h"
#else
#include "Secrets.example.h"
#endif

namespace {
constexpr uint32_t kRetryMinMs = 5000;
constexpr uint32_t kRetryMaxMs = 60000;
constexpr uint32_t kWifiRetryMs = 15000;
constexpr time_t kClockMinimum = 1704067200;  // 2024-01-01 UTC

// PubSubClient calls the two-argument connect(); cap its TCP/handshake wait in
// the network task rather than letting an unavailable broker stall app.update().
class BoundedTlsClient : public WiFiClientSecure {
public:
    using WiFiClientSecure::connect;
    int connect(const char* host, uint16_t port) override {
        return WiFiClientSecure::connect(host, port, 3000);
    }
    int connect(IPAddress ip, uint16_t port) override {
        return WiFiClientSecure::connect(ip, port, 3000);
    }
};

bool hasConfiguration() {
    const char* ca = Secrets::kMqttRootCa;
    return Secrets::kWifiSsid && Secrets::kWifiSsid[0] &&
           Secrets::kWifiPassword && Secrets::kMqttHost && Secrets::kMqttHost[0] &&
           Secrets::kMqttUsername && Secrets::kMqttUsername[0] &&
           Secrets::kMqttPassword && Secrets::kMqttPassword[0] &&
           Secrets::kMqttClientId && Secrets::kMqttClientId[0] &&
           Secrets::kMqttPort == 8883 && ca && strstr(ca, "-----BEGIN CERTIFICATE-----");
}
}  // namespace

void MqttService::begin(MessageHandler handler, void* context) {
    if (worker_ != nullptr) return;
    handler_ = handler;
    context_ = context;
    if (!hasConfiguration()) {
        Serial.println("MQTT disabled: complete local Secrets.h and deployment root CA first.");
        return;
    }

    outgoing_ = xQueueCreate(4, sizeof(Packet));
    incoming_ = xQueueCreate(4, sizeof(Packet));
    if (outgoing_ == nullptr || incoming_ == nullptr ||
        xTaskCreate(&MqttService::runWorker, "agriguard-mqtt", 8192, this, 1, &worker_) != pdPASS) {
        if (outgoing_ != nullptr) vQueueDelete(outgoing_);
        if (incoming_ != nullptr) vQueueDelete(incoming_);
        outgoing_ = nullptr;
        incoming_ = nullptr;
        worker_ = nullptr;
        Serial.println("MQTT disabled: network task or queue allocation failed.");
    }
}

void MqttService::update(uint32_t nowMs) {
    (void)nowMs;
    if (incoming_ == nullptr) return;
    Packet packet{};
    // Bounded dispatch; handlers run on the same thread as the controllers.
    for (int i = 0; i < 4 && xQueueReceive(incoming_, &packet, 0) == pdTRUE; ++i) {
        if (handler_ != nullptr && packet.generation == generation_.load() &&
            millis() - packet.queuedAt < kPacketMaxAgeMs) {
            handler_(packet.topic, packet.payload, packet.length, context_);
        }
    }
}

bool MqttService::publishJson(const char* topic, const char* jsonPayload) {
    // Snapshot before checking connected: a disconnect/reconnect during this
    // enqueue cannot relabel a pre-outage packet as part of the new connection.
    const uint32_t generation = generation_.load();
    if (!connected_.load() || outgoing_ == nullptr || topic == nullptr || jsonPayload == nullptr) return false;
    const size_t topicLength = strnlen(topic, kTopicSize);
    const size_t payloadLength = strnlen(jsonPayload, kPayloadSize);
    if (topicLength == 0 || topicLength >= kTopicSize || payloadLength == 0 || payloadLength >= kPayloadSize) return false;

    Packet packet{};
    memcpy(packet.topic, topic, topicLength + 1);
    memcpy(packet.payload, jsonPayload, payloadLength + 1);
    packet.length = static_cast<uint16_t>(payloadLength);
    packet.queuedAt = millis();
    packet.generation = generation;
    return xQueueSend(outgoing_, &packet, 0) == pdTRUE;
}

void MqttService::runWorker(void* context) {
    static_cast<MqttService*>(context)->networkLoop();
    vTaskDelete(nullptr);
}

void MqttService::markDisconnected() {
    if (connected_.exchange(false)) generation_.fetch_add(1);
}

void MqttService::discardPending() {
    Packet packet{};
    while (xQueueReceive(outgoing_, &packet, 0) == pdTRUE) {}
    while (xQueueReceive(incoming_, &packet, 0) == pdTRUE) {}
}

void MqttService::networkLoop() {
    BoundedTlsClient tls;
    tls.setCACert(Secrets::kMqttRootCa);
    tls.setHandshakeTimeout(3);
    PubSubClient client(tls);
    client.setServer(Secrets::kMqttHost, Secrets::kMqttPort);
    client.setSocketTimeout(2);
    client.setKeepAlive(30);
    if (!client.setBufferSize(512)) {
        Serial.println("MQTT disabled: packet buffer allocation failed.");
        // Queue handles stay valid; no publisher can enter while disconnected.
        for (;;) vTaskDelay(pdMS_TO_TICKS(1000));
    }
    client.setCallback([this](char* topic, uint8_t* payload, unsigned int length) {
        if (topic == nullptr || payload == nullptr || length == 0 || length >= kPayloadSize) return;
        const size_t topicLength = strnlen(topic, kTopicSize);
        if (topicLength == 0 || topicLength >= kTopicSize) return;
        Packet packet{};
        memcpy(packet.topic, topic, topicLength + 1);
        memcpy(packet.payload, payload, length);
        packet.length = static_cast<uint16_t>(length);
        packet.queuedAt = millis();
        packet.generation = generation_.load();
        xQueueSend(incoming_, &packet, 0);  // Full queue: discard, never block MQTT.
    });

    WiFi.mode(WIFI_STA);
    WiFi.setAutoReconnect(true);
    uint32_t retryDelay = kRetryMinMs;
    uint32_t lastMqttAttempt = millis() - retryDelay;
    uint32_t lastWifiAttempt = millis() - kWifiRetryMs;
    bool clockStarted = false;
    for (;;) {
        const uint32_t now = millis();
        if (WiFi.status() != WL_CONNECTED) {
            markDisconnected();
            if (client.connected()) client.disconnect();
            discardPending();
            if (now - lastWifiAttempt >= kWifiRetryMs) {
                lastWifiAttempt = now;
                WiFi.begin(Secrets::kWifiSsid, Secrets::kWifiPassword);
                Serial.println("Wi-Fi connecting; MQTT waiting.");
            }
        } else {
            if (!clockStarted) {
                configTime(0, 0, "pool.ntp.org", "time.google.com");
                clockStarted = true;
            }
            if (time(nullptr) < kClockMinimum) {
                markDisconnected();
                discardPending();
            } else if (!client.connected()) {
                markDisconnected();
                discardPending();
                if (now - lastMqttAttempt >= retryDelay) {
                    lastMqttAttempt = now;
                    if (client.connect(Secrets::kMqttClientId, Secrets::kMqttUsername, Secrets::kMqttPassword) &&
                        client.subscribe(AppConfig::Topics::kCmdBuzzer, 0)) {
                        retryDelay = kRetryMinMs;
                        connected_.store(true);
                        Serial.println("MQTT TLS connected.");
                    } else {
                        client.disconnect();
                        tls.stop();
                        retryDelay = retryDelay < kRetryMaxMs / 2 ? retryDelay * 2 : kRetryMaxMs;
                        Serial.println("MQTT connect/subscribe failed; retry scheduled.");
                    }
                }
            } else if (!client.loop()) {
                markDisconnected();
                discardPending();
            } else {
                connected_.store(true);
                Packet packet{};
                for (int i = 0; i < 4 && xQueueReceive(outgoing_, &packet, 0) == pdTRUE; ++i) {
                    if (packet.generation != generation_.load() ||
                        millis() - packet.queuedAt >= kPacketMaxAgeMs) continue;
                    if (!client.publish(packet.topic, packet.payload, packet.length, false)) {
                        markDisconnected();
                        client.disconnect();
                        tls.stop();
                        discardPending();
                        break;
                    }
                }
            }
        }
        vTaskDelay(pdMS_TO_TICKS(20));
    }
}
