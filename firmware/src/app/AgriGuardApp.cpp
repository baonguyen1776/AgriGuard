#include "app/AgriGuardApp.h"

#include "AppConfig.h"

#include <cstdio>
#include <cstring>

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
                      AppConfig::Roof::kOpenAngleDeg),
      mqtt_(log) {}

void AgriGuardApp::begin() {
    dhtSensor_.begin();
    rainSensor_.begin();
    buzzerActuator_.begin();
    servoActuator_.begin();
    roofController_.begin();
    mqtt_.begin(&AgriGuardApp::onMqttMessage, this);

    log_.println("AgriGuard started: CB2 MQTT enabled; verify pins before hardware run.");
}

void AgriGuardApp::update() {
    const uint32_t nowMs = millis();

    // Check the local deadline before handling network commands, including repeat ON.
    if (buzzerController_.update(nowMs)) {
        pendingBuzzerReason_ = "AUTO_OFF";
        log_.println("[CB2] AUTO_OFF");
    }
    mqtt_.update(nowMs);

    // CB1 (Bảo): Đọc DHT11 mỗi 2s -> đóng gói JSON gửi MQTT
    if (dhtSensor_.poll(nowMs) && dhtSensor_.latest().valid) {
        // TODO (Bảo - CB1): Format JSON từ `dhtSensor_.latest()` và gọi `mqtt_.publishJson(...)`
    }

    // NC1 (Kiệt): Kiểm tra mưa/khô tự động đóng/mở mái -> nếu đổi trạng thái thì báo MQTT
    if (roofController_.update(nowMs)) {
        // TODO (Kiệt - NC1): Format JSON góc mái đã ra lệnh và gọi `mqtt_.publishJson(...)`
    }

    publishBuzzerStatus(millis());
}

void AgriGuardApp::onMqttMessage(const char* topic, const uint8_t* payload, size_t length, void* ctx) {
    if (ctx != nullptr) {
        static_cast<AgriGuardApp*>(ctx)->handleInboundMessage(topic, payload, length);
    }
}

void AgriGuardApp::handleInboundMessage(const char* topic, const uint8_t* payload, size_t length) {
    if (!topic || std::strcmp(topic, AppConfig::Topics::kCmdBuzzer) != 0) return;
    const auto result = buzzerController_.handleCommand(payload, length, mqtt_.unixTimeMs(), millis());
    pendingBuzzerReason_ = BuzzerController::commandReason(result);
    log_.print("[CB2] ");
    log_.println(pendingBuzzerReason_);
    // Try to queue each acknowledgement before processing the next command.
    lastBuzzerStatusAttemptMs_ = millis() - 100;
    publishBuzzerStatus(millis());
}

void AgriGuardApp::publishBuzzerStatus(uint32_t nowMs) {
    if (!mqtt_.isConnected()) return;
    const uint32_t generation = mqtt_.connectionGeneration();
    if (generation != lastConnectionGeneration_) {
        lastConnectionGeneration_ = generation;
        if (!pendingBuzzerReason_) pendingBuzzerReason_ = "STATE_SYNC";
        lastBuzzerStatusAttemptMs_ = nowMs - 100;
    }
    if (!pendingBuzzerReason_ &&
        nowMs - lastBuzzerStatusMs_ < AppConfig::Timing::kBuzzerStatusIntervalMs) return;
    if (nowMs - lastBuzzerStatusAttemptMs_ < 100) return;
    lastBuzzerStatusAttemptMs_ = nowMs;
    char payload[96];
    std::snprintf(payload, sizeof(payload), "{\"ringing\":%s,\"reason\":\"%s\"}",
                  buzzerController_.isRinging() ? "true" : "false",
                  pendingBuzzerReason_ ? pendingBuzzerReason_ : "STATE_SYNC");
    if (mqtt_.publishJson(AppConfig::Topics::kStatusBuzzer, payload)) {
        pendingBuzzerReason_ = nullptr;
        lastBuzzerStatusMs_ = nowMs;
    }
}
