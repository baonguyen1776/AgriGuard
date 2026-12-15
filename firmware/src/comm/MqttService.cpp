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
std::atomic<bool> clockSynced{false};  ///< Đã đồng bộ giờ NTP

/// Callback bật cờ khi đồng bộ xong giờ NTP
void onTimeSync(struct timeval* value) {
    clockSynced.store(
        value && static_cast<uint64_t>(value->tv_sec) * 1000 >=
        AppConfig::Mqtt::kEarliestEpochMs
    );
}

/// Kiểm tra Secrets.h đã điền giá trị thật chưa
bool isConfigured(const char* value) {
    return value && *value 
        && !std::strstr(value, "YOUR_") 
        && !std::strstr(value, "your-deployment");
}
}  // namespace

void MqttService::begin(MessageHandler handler, void* context) {
    if (_client) return;
    _handler = handler;
    _context = context;
    if (!isConfigured(Secrets::kWifiSsid) || !isConfigured(Secrets::kMqttHost) ||
        Secrets::kMqttPort != 8883 ||
        std::strstr(Secrets::kWifiPassword, "YOUR_") ||
        !isConfigured(Secrets::kMqttUsername) || !isConfigured(Secrets::kMqttPassword) ||
        !isConfigured(Secrets::kMqttClientId)) {
        _log.println("[MQTT] Configure firmware/include/Secrets.h before connecting.");
        return;
    }
    _incomingQueue = xQueueCreate(8, sizeof(Message));
    _outgoingQueue = xQueueCreate(8, sizeof(Message));
    if (!_incomingQueue || !_outgoingQueue) {
        if (_incomingQueue) vQueueDelete(_incomingQueue);
        if (_outgoingQueue) vQueueDelete(_outgoingQueue);
        _incomingQueue = _outgoingQueue = nullptr;
        _log.println("[MQTT] Queue allocation failed.");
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
    _client = esp_mqtt_client_init(&config);
    if (!_client || 
        esp_mqtt_client_register_event(
            _client, MQTT_EVENT_ANY,
            &MqttService::onEvent, this
        ) != ESP_OK) {
        if (_client) esp_mqtt_client_destroy(_client);
        _client = nullptr;
        vQueueDelete(_incomingQueue);
        vQueueDelete(_outgoingQueue);
        _incomingQueue = _outgoingQueue = nullptr;
        _log.println("[MQTT] Client initialization failed.");
        return;
    }
    // Tách gửi mạng sang task riêng để không làm treo vòng điều khiển chính
    if (xTaskCreate(&MqttService::transmitTask, "mqtt-tx", 4096, this, 1, nullptr) != pdPASS) {
        esp_mqtt_client_destroy(_client);
        _client = nullptr;
        vQueueDelete(_incomingQueue);
        vQueueDelete(_outgoingQueue);
        _incomingQueue = _outgoingQueue = nullptr;
        _log.println("[MQTT] Transmit task creation failed.");
        return;
    }
    WiFi.persistent(false);
    WiFi.mode(WIFI_STA);
    WiFi.setAutoReconnect(true);
    WiFi.begin(Secrets::kWifiSsid, Secrets::kWifiPassword);
    esp_sntp_set_time_sync_notification_cb(&onTimeSync);
    configTime(0, 0, "pool.ntp.org", "time.google.com", "time.cloudflare.com");
    if (esp_mqtt_client_start(_client) != ESP_OK) {
        _log.println("[MQTT] Client start failed; restart device to retry.");
        return;
    }
    _log.println("[MQTT] Wi-Fi, SNTP and TLS MQTT started asynchronously.");
}

void MqttService::update(uint32_t nowMs) {
    (void)nowMs;
    if (!_incomingQueue) return;
    Message message{};
    // Tối đa 4 gói mỗi lượt để không trễ còi 3s và GPIO trên loop()
    for (int i = 0; i < 4 && xQueueReceive(_incomingQueue, &message, 0) == pdTRUE; ++i) {
        if (_handler && isConnected() && message.generation == _generation.load()) {
            _handler(message.topic, message.payload, message.length, _context);
        }
    }
}

bool MqttService::publishJson(const char* topic, const char* jsonPayload) {
    const uint32_t generation = _generation.load();
    if (!isConnected() || !_outgoingQueue || !topic || !jsonPayload) return false;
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
    return xQueueSend(_outgoingQueue, &message, 0) == pdTRUE;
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
        if (xQueueReceive(self._outgoingQueue, &message, portMAX_DELAY) == pdTRUE &&
            self.isConnected() && message.generation == self._generation.load() &&
            static_cast<uint32_t>(millis() - message.queuedAtMs) < 1000) {
            // QoS 0, không retain; STATE_SYNC tự đồng bộ lại khi reconnect
            if (esp_mqtt_client_publish(self._client, message.topic,
                    reinterpret_cast<const char*>(message.payload), message.length,
                    0, 0) < 0) {
                self._log.println("[MQTT] Status publish failed; heartbeat will retry state.");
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
            _connected.store(false);
            _generation.fetch_add(1);
            _receiving = false;
            _subscriptionId = esp_mqtt_client_subscribe(_client, AppConfig::Topics::kCmdBuzzer, 0);
            _log.println("[MQTT] TLS connected; waiting for buzzer subscription.");
            break;
        case MQTT_EVENT_SUBSCRIBED:
            if (_subscriptionId >= 0 && event->msg_id == _subscriptionId) {
                _connected.store(true);
                _log.println("[MQTT] Ready: subscribed agriguard/cmd/buzzer.");
            }
            break;
        case MQTT_EVENT_DISCONNECTED:
            _connected.store(false);
            _receiving = false;
            _log.println("[MQTT] Disconnected; local buzzer timer remains active.");
            break;
        case MQTT_EVENT_DATA: receiveFragment(event); break;
        case MQTT_EVENT_ERROR:
            _log.println("[MQTT] Connection error; check Wi-Fi, NTP, host, TLS CA and broker ACL.");
            break;
        default: break;
    }
}

void MqttService::queueIncoming() {
    if (xQueueSend(_incomingQueue, &_incoming, 0) != pdTRUE) {
        _log.println("[MQTT] Command queue full; command dropped (no acknowledgement).");
    }
    _receiving = false;
}

void MqttService::receiveFragment(esp_mqtt_event_handle_t event) {
    if (event->current_data_offset == 0) {
        _receiving = false;
        const size_t topicLength = std::strlen(AppConfig::Topics::kCmdBuzzer);
        if (!event->topic || event->topic_len != static_cast<int>(topicLength) ||
            std::memcmp(event->topic, AppConfig::Topics::kCmdBuzzer, topicLength) != 0) return;
        _incoming = Message{};
        std::memcpy(_incoming.topic, AppConfig::Topics::kCmdBuzzer, topicLength + 1);
        _incoming.generation = _generation.load();
        if (event->retain || event->total_data_len <= 0 ||
            event->total_data_len > static_cast<int>(AppConfig::Mqtt::kMaxPayloadBytes)) {
            // Đặt length = 0 để từ chối gói rỗng/lỗi/retained (không kích hoạt còi)
            queueIncoming();
            return;
        }
        _expectedBytes = static_cast<size_t>(event->total_data_len);
        _fragmentBytes = 0;
        _receiving = true;
    }
    if (!_receiving) return;
    if (event->data_len < 0 || event->current_data_offset != static_cast<int>(_fragmentBytes) ||
        event->total_data_len != static_cast<int>(_expectedBytes) ||
        _fragmentBytes + event->data_len > _expectedBytes ||
        (event->data_len && !event->data)) {
        _incoming.length = 0;
        queueIncoming();
        return;
    }
    if (event->data_len) std::memcpy(_incoming.payload + _fragmentBytes, event->data, event->data_len);
    _fragmentBytes += event->data_len;
    if (_fragmentBytes == _expectedBytes) {
        _incoming.length = _expectedBytes;
        queueIncoming();
    }
}
