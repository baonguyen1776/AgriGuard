#pragma once

#include <stddef.h>
#include <stdint.h>
#include <atomic>

#include "AppConfig.h"
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "mqtt_client.h"

class Print;

/**
 * @brief Quản lý Wi-Fi, giờ NTP và kết nối MQTT TLS (cổng 8883)
 */
class MqttService {
public:
    /// Hàm callback gọi khi có tin MQTT gửi tới
    using MessageHandler = void (*)(const char* topic, const uint8_t* payload, size_t length, void* ctx);

    /// Khởi tạo với cổng log (Serial)
    explicit MqttService(Print& log) : _log(log) {}

    /**
     * @brief Khởi động Wi-Fi, NTP và kết nối MQTT
     * @param handler Hàm xử lý tin nhận về
     * @param context Con trỏ ngữ cảnh truyền lại cho handler
     */
    void begin(MessageHandler handler = nullptr, void* context = nullptr);

    /// Đọc tin từ hàng đợi nhận và gọi callback trên loop() (tối đa 4 gói/lượt)
    void update(uint32_t nowMs);

    /**
     * @brief Đẩy chuỗi JSON vào hàng đợi gửi (không chặn loop)
     * @param topic Tên topic MQTT đích
     * @param jsonPayload Chuỗi JSON cần gửi
     * @return true nếu đẩy vào hàng đợi thành công
     */
    bool publishJson(const char* topic, const char* jsonPayload);

    /// Trả về true khi đã kết nối MQTT và subscribe xong
    bool isConnected() const { return _connected.load(); }

    /// Số lần kết nối thành công (tăng mỗi lần reconnect)
    uint32_t connectionGeneration() const { return _generation.load(); }

    /// Giờ Unix hiện tại (ms), trả về 0 nếu chưa sync NTP
    uint64_t unixTimeMs() const;

private:
    /// Gói tin truyền qua hàng đợi FreeRTOS
    struct Message {
        char topic[AppConfig::Mqtt::kMaxTopicBytes];            ///< Tên topic
        uint8_t payload[AppConfig::Mqtt::kMaxPayloadBytes + 1]; ///< Nội dung JSON
        size_t length;                                          ///< Độ dài payload
        uint32_t generation;                                    ///< Thế hệ kết nối
        uint32_t queuedAtMs;                                    ///< Lúc đưa vào hàng đợi
    };

    /// Callback tĩnh chuyển sự kiện từ ESP-IDF sang handleEvent()
    static void onEvent(void* context, esp_event_base_t base, int32_t id, void* data);

    /// Task nền gửi các gói từ hàng đợi ra mạng
    static void transmitTask(void* context);

    /// Xử lý sự kiện kết nối, ngắt kết nối, nhận tin MQTT
    void handleEvent(esp_mqtt_event_handle_t event);

    /// Ghép các mảnh payload nhận về và bỏ gói retained
    void receiveFragment(esp_mqtt_event_handle_t event);

    /// Đưa gói tin đã nhận xong vào hàng đợi xử lý
    void queueIncoming();

    Print& _log;                                ///< Cổng xuất log
    MessageHandler _handler = nullptr;          ///< Hàm xử lý tin đến
    void* _context = nullptr;                   ///< Ngữ cảnh của _handler
    esp_mqtt_client_handle_t _client = nullptr; ///< Client MQTT ESP-IDF
    QueueHandle_t _incomingQueue = nullptr;     ///< Hàng đợi nhận tin
    QueueHandle_t _outgoingQueue = nullptr;     ///< Hàng đợi gửi tin
    std::atomic<bool> _connected{false};        ///< Đã kết nối và subscribe xong
    std::atomic<uint32_t> _generation{0};       ///< Đếm số lần kết nối
    int _subscriptionId = -1;                   ///< ID lượt subscribe lệnh còi
    Message _incoming{};                        ///< Bộ đệm ghép mảnh tin đến
    size_t _fragmentBytes = 0;                  ///< Số byte đã ghép
    size_t _expectedBytes = 0;                  ///< Tổng số byte của gói
    bool _receiving = false;                    ///< Đang nhận mảnh tin
};
