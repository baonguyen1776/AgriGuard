#pragma once

#include <Arduino.h>

#include "actuators/BuzzerActuator.h"
#include "actuators/ServoActuator.h"
#include "comm/MqttService.h"
#include "controllers/BuzzerController.h"
#include "controllers/RoofController.h"
#include "sensors/DhtSensor.h"
#include "sensors/RainSensor.h"

/**
 * @brief Bộ điều phối trung tâm (Composition Root) của firmware AgriGuard.
 * @note Hợp thành các cảm biến, cơ cấu chấp hành, bộ điều khiển và dịch vụ MQTT;
 *       tách toàn bộ logic phần cứng ra khỏi main.cpp.
 */
class AgriGuardApp {
public:
    /**
     * @brief Khởi tạo AgriGuardApp với luồng xuất log được tiêm từ ngoài (Dependency Injection).
     * @param log Đối tượng xuất log (ví dụ Serial) kế thừa lớp Print.
     */
    explicit AgriGuardApp(Print& log);

    /**
     * @brief Khởi tạo toàn bộ phần cứng (cảm biến, còi, servo) rồi khởi động Wi-Fi/SNTP/MQTT.
     * @note Khởi tạo phần cứng trước để chức năng tự động đóng/mở mái (NC1) vẫn chạy khi mất mạng.
     */
    void begin();

    /**
     * @brief Vòng lặp điều phối không chặn, được gọi định kỳ từ loop().
     * @note Thứ tự ưu tiên: tự ngắt còi 3s -> nhận MQTT -> cập nhật mái -> đồng bộ còi -> đọc/gửi DHT11 (CB1).
     */
    void update();

private:
    /**
     * @brief Hàm cầu nối tĩnh (C-callback) chuyển bản tin MQTT nhận được về đúng thực thể AgriGuardApp.
     * @param topic Chuỗi tên topic MQTT.
     * @param payload Con trỏ tới dữ liệu thô nhận được.
     * @param length Độ dài payload tính theo byte.
     * @param ctx Con trỏ ngữ cảnh (this) truyền lúc gọi _mqtt.begin().
     */
    static void onMqttMessage(const char* topic, const uint8_t* payload, size_t length, void* ctx);

    /**
     * @brief Xử lý bản tin điều khiển gửi tới thiết bị (hiện tại là lệnh bật/tắt còi CB2).
     * @param topic Chuỗi tên topic MQTT.
     * @param payload Con trỏ tới payload JSON.
     * @param length Độ dài payload tính theo byte.
     */
    void handleInboundMessage(const char* topic, const uint8_t* payload, size_t length);

    /**
     * @brief Đóng gói và gửi trạng thái còi lên MQTT khi có xác nhận lệnh, reconnect hoặc tới nhịp heartbeat 2s.
     * @param nowMs Thời điểm hiện tại theo millis() (ms).
     */
    void publishBuzzerStatus(uint32_t nowMs);

    /**
     * @brief Cập nhật logic đóng/mở mái theo cảm biến mưa và gửi trạng thái/góc servo lên MQTT.
     * @param nowMs Thời điểm hiện tại theo millis() (ms).
     */
    void updateRoof(uint32_t nowMs);

    /**
     * @brief [CB1 - Bảo] Kiểm tra lại số đo DHT11, đóng gói JSON và đẩy lên topic agriguard/telemetry/dht11.
     * @param reading Mẫu đo nhiệt độ, độ ẩm mới nhất đọc từ DhtSensor.
     */
    void publishDhtReading(const DhtReading& reading);

    Print& _log;
    DhtSensor _dhtSensor;
    RainSensor _rainSensor;
    BuzzerActuator _buzzerActuator;
    ServoActuator _servo1;
    ServoActuator _servo2;
    BuzzerController _buzzerController;
    RoofController _roofController;
    MqttService _mqtt;
    const char* _pendingBuzzerReason = nullptr;
    uint64_t _pendingIssuedAtMs = 0;
    uint32_t _lastRoofStatusMs = 0;
    uint32_t _roofConnectionGeneration = 0;
    uint32_t _roofSignalSinceMs = 0;
    bool _roofStatusInitialized = false;
    bool _roofStatusWet = false;
    bool _roofPending = true;
    uint32_t _lastBuzzerStatusMs = 0;
    uint32_t _lastBuzzerStatusAttemptMs = 0;
    uint32_t _lastConnectionGeneration = 0;
};
