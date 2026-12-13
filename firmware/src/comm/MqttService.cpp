#include "MqttService.h"

#include <Arduino.h>
#include <WiFi.h>
#include <cstring>
#include <sys/time.h>

#include "esp_crt_bundle.h"
#include "esp_sntp.h"

#if defined(AGRIGUARD_VERIFY_CONFIG)
#include "Secrets.example.h"
#elif __has_include("Secrets.h")
#include "Secrets.h"
#else
#include "Secrets.example.h"
#endif

namespace {
std::atomic<bool> clockSynced{false};
void onTimeSync(struct timeval* value) {
    clockSynced.store(value && static_cast<uint64_t>(value->tv_sec) * 1000 >=
                                  AppConfig::Mqtt::kEarliestEpochMs);
}

bool isConfigured(const char* value) {
    return value && *value && !std::strstr(value, "YOUR_") &&
           !std::strstr(value, "your-deployment");
}
}  // namespace

void MqttService::begin(MessageHandler handler, void* context) {
    if (client_) return;
    handler_ = handler;
    context_ = context;
    if (!isConfigured(Secrets::kWifiSsid) || !isConfigured(Secrets::kMqttHost) ||
        Secrets::kMqttPort != 8883 ||
        std::strstr(Secrets::kWifiPassword, "YOUR_") ||
        !isConfigured(Secrets::kMqttUsername) || !isConfigured(Secrets::kMqttPassword) ||
        !isConfigured(Secrets::kMqttClientId)) {
        log_.println("[MQTT] Configure firmware/include/Secrets.h before connecting.");
        return;
    }
    incomingQueue_ = xQueueCreate(8, sizeof(Message));
    outgoingQueue_ = xQueueCreate(8, sizeof(Message));
    if (!incomingQueue_ || !outgoingQueue_) {
        if (incomingQueue_) vQueueDelete(incomingQueue_);
        if (outgoingQueue_) vQueueDelete(outgoingQueue_);
        incomingQueue_ = outgoingQueue_ = nullptr;
        log_.println("[MQTT] Queue allocation failed.");
        return;
    }

    esp_mqtt_client_config_t config{};
    config.broker.address.hostname = Secrets::kMqttHost;
    config.broker.address.port = Secrets::kMqttPort;
    config.broker.address.transport = MQTT_TRANSPORT_OVER_SSL;
    config.broker.verification.crt_bundle_attach = esp_crt_bundle_attach;
    config.credentials.client_id = Secrets::kMqttClientId;
    config.credentials.username = Secrets::kMqttUsername;
    config.credentials.authentication.password = Secrets::kMqttPassword;
    config.session.protocol_ver = MQTT_PROTOCOL_V_3_1_1;
    config.session.keepalive = 30;
    config.session.disable_clean_session = false;
    config.network.reconnect_timeout_ms = AppConfig::Mqtt::kReconnectIntervalMs;
    config.network.timeout_ms = 5000;
    config.buffer.size = 1024;
    config.outbox.limit = 2048;
    client_ = esp_mqtt_client_init(&config);
    if (!client_ || esp_mqtt_client_register_event(client_, MQTT_EVENT_ANY,
                                                  &MqttService::onEvent, this) != ESP_OK) {
        if (client_) esp_mqtt_client_destroy(client_);
        client_ = nullptr;
        vQueueDelete(incomingQueue_);
        vQueueDelete(outgoingQueue_);
        incomingQueue_ = outgoingQueue_ = nullptr;
        log_.println("[MQTT] Client initialization failed.");
        return;
    }
    // Network writes may block; the dedicated task keeps them off the control loop.
    if (xTaskCreate(&MqttService::transmitTask, "mqtt-tx", 4096, this, 1, nullptr) != pdPASS) {
        esp_mqtt_client_destroy(client_);
        client_ = nullptr;
        vQueueDelete(incomingQueue_);
        vQueueDelete(outgoingQueue_);
        incomingQueue_ = outgoingQueue_ = nullptr;
        log_.println("[MQTT] Transmit task creation failed.");
        return;
    }
    WiFi.persistent(false);
    WiFi.mode(WIFI_STA);
    WiFi.setAutoReconnect(true);
    WiFi.begin(Secrets::kWifiSsid, Secrets::kWifiPassword);
    esp_sntp_set_time_sync_notification_cb(&onTimeSync);
    configTime(0, 0, "pool.ntp.org", "time.google.com", "time.cloudflare.com");
    if (esp_mqtt_client_start(client_) != ESP_OK) {
        log_.println("[MQTT] Client start failed; restart device to retry.");
        return;
    }
    log_.println("[MQTT] Wi-Fi, SNTP and TLS MQTT started asynchronously.");
}

void MqttService::update(uint32_t nowMs) {
    (void)nowMs;
    if (!incomingQueue_) return;
    Message message{};
    // Bounded work per loop; GPIO and the 3s deadline stay on the Arduino task.
    for (int i = 0; i < 4 && xQueueReceive(incomingQueue_, &message, 0) == pdTRUE; ++i) {
        if (handler_ && isConnected() && message.generation == generation_.load()) {
            handler_(message.topic, message.payload, message.length, context_);
        }
    }
}

bool MqttService::publishJson(const char* topic, const char* jsonPayload) {
    const uint32_t generation = generation_.load();
    if (!isConnected() || !outgoingQueue_ || !topic || !jsonPayload) return false;
    const size_t topicLength = std::strlen(topic);
    const size_t length = std::strlen(jsonPayload);
    if (topicLength == 0 || topicLength >= AppConfig::Mqtt::kMaxTopicBytes ||
        length > AppConfig::Mqtt::kMaxPayloadBytes) return false;
    Message message{};
    std::memcpy(message.topic, topic, topicLength + 1);
    std::memcpy(message.payload, jsonPayload, length + 1);
    message.length = length;
    message.generation = generation;
    message.queuedAtMs = millis();
    return xQueueSend(outgoingQueue_, &message, 0) == pdTRUE;
}

uint64_t MqttService::unixTimeMs() const {
    if (!clockSynced.load()) return 0;
    timeval value{};
    gettimeofday(&value, nullptr);
    return static_cast<uint64_t>(value.tv_sec) * 1000 + value.tv_usec / 1000;
}

void MqttService::transmitTask(void* context) {
    auto& self = *static_cast<MqttService*>(context);
    Message message{};
    for (;;) {
        if (xQueueReceive(self.outgoingQueue_, &message, portMAX_DELAY) == pdTRUE &&
            self.isConnected() && message.generation == self.generation_.load() &&
            static_cast<uint32_t>(millis() - message.queuedAtMs) < 1000) {
            // QoS 0, no retain/outbox replay after reconnect; STATE_SYNC repairs loss.
            if (esp_mqtt_client_publish(self.client_, message.topic,
                    reinterpret_cast<const char*>(message.payload), message.length,
                    0, 0) < 0) {
                self.log_.println("[MQTT] Status publish failed; heartbeat will retry state.");
            }
        }
    }
}

void MqttService::onEvent(void* context, esp_event_base_t, int32_t, void* data) {
    static_cast<MqttService*>(context)->handleEvent(static_cast<esp_mqtt_event_handle_t>(data));
}

void MqttService::handleEvent(esp_mqtt_event_handle_t event) {
    switch (event->event_id) {
        case MQTT_EVENT_CONNECTED:
            connected_.store(false);
            generation_.fetch_add(1);
            receiving_ = false;
            subscriptionId_ = esp_mqtt_client_subscribe(client_, AppConfig::Topics::kCmdBuzzer, 0);
            log_.println("[MQTT] TLS connected; waiting for buzzer subscription.");
            break;
        case MQTT_EVENT_SUBSCRIBED:
            if (subscriptionId_ >= 0 && event->msg_id == subscriptionId_) {
                connected_.store(true);
                log_.println("[MQTT] Ready: subscribed agriguard/cmd/buzzer.");
            }
            break;
        case MQTT_EVENT_DISCONNECTED:
            connected_.store(false);
            receiving_ = false;
            log_.println("[MQTT] Disconnected; local buzzer timer remains active.");
            break;
        case MQTT_EVENT_DATA: receiveFragment(event); break;
        case MQTT_EVENT_ERROR:
            log_.println("[MQTT] Connection error; check Wi-Fi, NTP, host, TLS CA and broker ACL.");
            break;
        default: break;
    }
}

void MqttService::queueIncoming() {
    if (xQueueSend(incomingQueue_, &incoming_, 0) != pdTRUE) {
        log_.println("[MQTT] Command queue full; command dropped (no acknowledgement).");
    }
    receiving_ = false;
}

void MqttService::receiveFragment(esp_mqtt_event_handle_t event) {
    if (event->current_data_offset == 0) {
        receiving_ = false;
        const size_t topicLength = std::strlen(AppConfig::Topics::kCmdBuzzer);
        if (!event->topic || event->topic_len != static_cast<int>(topicLength) ||
            std::memcmp(event->topic, AppConfig::Topics::kCmdBuzzer, topicLength) != 0) return;
        incoming_ = Message{};
        std::memcpy(incoming_.topic, AppConfig::Topics::kCmdBuzzer, topicLength + 1);
        incoming_.generation = generation_.load();
        if (event->retain || event->total_data_len <= 0 ||
            event->total_data_len > static_cast<int>(AppConfig::Mqtt::kMaxPayloadBytes)) {
            // length=0 is decoded as CMD_INVALID; a retained ON never reaches GPIO.
            queueIncoming();
            return;
        }
        expectedBytes_ = static_cast<size_t>(event->total_data_len);
        fragmentBytes_ = 0;
        receiving_ = true;
    }
    if (!receiving_) return;
    if (event->data_len < 0 || event->current_data_offset != static_cast<int>(fragmentBytes_) ||
        event->total_data_len != static_cast<int>(expectedBytes_) ||
        fragmentBytes_ + event->data_len > expectedBytes_ ||
        (event->data_len && !event->data)) {
        incoming_.length = 0;
        queueIncoming();
        return;
    }
    if (event->data_len) std::memcpy(incoming_.payload + fragmentBytes_, event->data, event->data_len);
    fragmentBytes_ += event->data_len;
    if (fragmentBytes_ == expectedBytes_) {
        incoming_.length = expectedBytes_;
        queueIncoming();
    }
}
