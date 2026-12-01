#include "app/AgriGuardApp.h"

#include "AppConfig.h"

AgriGuardApp::AgriGuardApp(Print& log)
    : log_(log),
      dhtSensor_(AppConfig::Pins::kDhtPin, AppConfig::Timing::kDhtReadIntervalMs),
      rainSensor_(AppConfig::Pins::kRainDoPin),
      buzzerActuator_(AppConfig::Pins::kBuzzerPin),
      servoActuator_(AppConfig::Pins::kServoPin,
                     AppConfig::Roof::kClosedAngleDeg,
                     AppConfig::Roof::kOpenAngleDeg),
      buzzerController_(buzzerActuator_, AppConfig::Timing::kBuzzerMaxDurationMs),
      roofController_(rainSensor_,
                      servoActuator_,
                      AppConfig::Timing::kRainWetDebounceMs,
                      AppConfig::Timing::kRainDryDebounceMs,
                      AppConfig::Roof::kClosedAngleDeg,
                      AppConfig::Roof::kOpenAngleDeg) {}

void AgriGuardApp::begin() {
    dhtSensor_.begin();
    rainSensor_.begin();
    buzzerActuator_.begin();
    servoActuator_.begin();
    roofController_.begin();
    mqtt_.begin(&AgriGuardApp::onMqttMessage, this);

    log_.println("AgriGuard OOP scaffold started; verify pins & Secrets.h before hardware run.");
}

void AgriGuardApp::update() {
    const uint32_t nowMs = millis();

    mqtt_.update(nowMs);

    // CB1 (Bảo): Đọc DHT11 mỗi 2s -> đóng gói JSON gửi MQTT
    if (dhtSensor_.poll(nowMs) && dhtSensor_.latest().valid) {
        // TODO (Bảo - CB1): Format JSON từ `dhtSensor_.latest()` và gọi `mqtt_.publishJson(...)`
    }

    // NC1 (Kiệt): Kiểm tra mưa/khô tự động đóng/mở mái -> nếu đổi trạng thái thì báo MQTT
    if (roofController_.update(nowMs)) {
        // TODO (Kiệt - NC1): Format JSON góc mái đã ra lệnh và gọi `mqtt_.publishJson(...)`
    }

    // CB2 (Kiệt): Tự dừng còi khi hết hạn 3s -> báo xác nhận trạng thái về MQTT
    if (buzzerController_.update(nowMs)) {
        // TODO (Kiệt - CB2): Gửi trạng thái còi đã tắt về `AppConfig::Topics::kStatusBuzzer`
    }
}

void AgriGuardApp::onMqttMessage(const char* topic, const uint8_t* payload, size_t length, void* ctx) {
    if (ctx != nullptr) {
        static_cast<AgriGuardApp*>(ctx)->handleInboundMessage(topic, payload, length);
    }
}

void AgriGuardApp::handleInboundMessage(const char* topic, const uint8_t* payload, size_t length) {
    // TODO (Kiệt - CB2): Giải mã lệnh từ `AppConfig::Topics::kCmdBuzzer`, gọi
    // `buzzerController_.handleCommand(...)` và gửi phản hồi xác nhận lên MQTT.
    (void)topic;
    (void)payload;
    (void)length;
}
