#include "app/AgriGuardApp.h"

#include "AppConfig.h"

#include <cmath>
#include <cstdio>
#include <cstring>

namespace {
/**
 * @brief Định dạng trường thời gian đo JSON nếu ESP32 đã đồng bộ đồng hồ SNTP.
 * @param field Mảng đệm cố định 40 byte nhận chuỗi `,"measuredAtMs":<epoch>` (hoặc giữ rỗng nếu chưa sync).
 * @param measuredAtMs Dấu thời gian Unix epoch tính bằng mili-giây; bằng 0 nếu chưa đồng bộ SNTP.
 */
void measurementTime(char (&field)[40], uint64_t measuredAtMs) {
    if (measuredAtMs) {
        std::snprintf(
            field, sizeof(field), ",\"measuredAtMs\":%llu",
            static_cast<unsigned long long>(measuredAtMs)
        );
    }
}
}  // namespace

AgriGuardApp::AgriGuardApp(Print& log)
    : _log(log),
      _dhtSensor(AppConfig::Pins::kDhtPin, AppConfig::Timing::kDhtReadIntervalMs),
      _rainSensor(AppConfig::Pins::kRainDoPin),
      _buzzerActuator(AppConfig::Pins::kBuzzerPin),
      _servo1(AppConfig::Pins::kServo1Pin),
      _servo2(AppConfig::Pins::kServo2Pin),
      _buzzerController(_buzzerActuator, AppConfig::Timing::kBuzzerMaxDurationMs),
      _roofController(_rainSensor, _servo1, _servo2),
      _mqtt(log) {}

void AgriGuardApp::begin() {
    _dhtSensor.begin();
    _rainSensor.begin();
    _buzzerActuator.begin();
    _roofController.begin();
    if (!_roofController.ready()) {
        _log.println("[NC1] Servo initialization failed, retrying.");
    }
    _mqtt.begin(&AgriGuardApp::onMqttMessage, this);
    _log.println("AgriGuard started.");
}

void AgriGuardApp::update() {
    const uint32_t nowMs = millis();

    // Kiểm tra hạn tự tắt cục bộ (3s) trước khi xử lý lệnh từ mạng, kể cả lệnh bật lặp lại.
    if (_buzzerController.update(nowMs)) {
        _pendingIssuedAtMs = 0;
        _pendingBuzzerReason = "AUTO_OFF";
        _lastBuzzerStatusAttemptMs = nowMs - 100;
        publishBuzzerStatus(nowMs);
        _log.println("[CB2] AUTO_OFF");
    }
    _mqtt.update(nowMs);

    updateRoof(nowMs);
    publishBuzzerStatus(millis());
    if (_dhtSensor.poll(nowMs)) {
        publishDhtReading(_dhtSensor.latest());
    }
}

void AgriGuardApp::publishDhtReading(const DhtReading& reading) {
    // Kiểm tra lớp thứ hai để chắc chắn không đóng gói JSON chứa NaN/Inf.
    if (!reading.valid || !std::isfinite(reading.temp) || !std::isfinite(reading.hum)) return;
    char timestamp[40] = {};
    measurementTime(timestamp, _mqtt.unixTimeMs());
    char payload[128];
    const int length = std::snprintf(payload, sizeof(payload),
        "{\"tempC\":%.1f,\"humPct\":%.1f,\"seq\":%lu%s}",
        reading.temp, reading.hum, static_cast<unsigned long>(reading.seq), timestamp);
    if (length > 0 && static_cast<size_t>(length) < sizeof(payload)) {
        _mqtt.publishJson(AppConfig::Topics::kTelemetryDht, payload);
    }
}

void AgriGuardApp::updateRoof(uint32_t nowMs) {
    const bool wasReady = _roofController.ready();
    const bool wasClosed = _roofController.isClosed();
    const bool updated = _roofController.update(nowMs);
    if (!_roofController.ready()) {
        if (wasReady) _log.println("[NC1] Servo PWM failed, suspending roof status.");
        return;
    }
    // RoofController vẫn lấy mẫu tín hiệu thô liên tục; chỉ lọc nhiễu 250 ms cho phần báo mưa lên MQTT (gồm cả isWet trong heartbeat).
    const bool closed = _roofController.isClosed();
    const bool wet = _roofController.isWet();
    if (updated) _roofSignalSinceMs = nowMs;
    const bool changed = !_roofStatusInitialized || !wasReady || closed != wasClosed ||
        (wet != _roofStatusWet && nowMs - _roofSignalSinceMs >= AppConfig::Timing::kRainStatusDebounceMs);
    if (changed) {
        _roofStatusInitialized = true;
        _roofStatusWet = wet;
        _roofPending = true;
    }
    const uint32_t generation = _mqtt.connectionGeneration();
    const bool due = _roofPending
                    || generation != _roofConnectionGeneration
                    || nowMs - _lastRoofStatusMs >= AppConfig::Timing::kRoofStatusIntervalMs;
    if (!changed && !(_mqtt.isConnected() && due)) return;

    char timestamp[40] = {};
    measurementTime(timestamp, _mqtt.unixTimeMs());
    char payload[160];
    std::snprintf(payload, sizeof(payload),
        "{\"state\":\"%s\",\"commandedAngleDeg\":%d,\"servo1AngleDeg\":%d,\"servo2AngleDeg\":%d,\"isWet\":%s%s}",
        closed ? "CLOSED" : "OPEN",
        closed ? AppConfig::Roof::kClosedAngleDeg : AppConfig::Roof::kOpenAngleDeg,
        _servo1.commandedAngle(), _servo2.commandedAngle(), _roofStatusWet ? "true" : "false",
        timestamp);
    if (changed) {
        _log.print("[NC1] ");
        _log.println(payload);
    }
    if (_mqtt.isConnected() && _mqtt.publishJson(AppConfig::Topics::kStatusRoof, payload)) {
        _roofPending = false;
        _roofConnectionGeneration = generation;
        _lastRoofStatusMs = nowMs;
    }
}

void AgriGuardApp::onMqttMessage(const char* topic, const uint8_t* payload, size_t length, void* ctx) {
    if (ctx != nullptr) {
        static_cast<AgriGuardApp*>(ctx)->handleInboundMessage(topic, payload, length);
    }
}

void AgriGuardApp::handleInboundMessage(const char* topic, const uint8_t* payload, size_t length) {
    if (!topic || std::strcmp(topic, AppConfig::Topics::kCmdBuzzer) != 0) return;
    
    const auto result = _buzzerController.handleCommand(payload, length, _mqtt.unixTimeMs(), millis(), &_pendingIssuedAtMs);
    _pendingBuzzerReason = BuzzerController::commandReason(result);
    _log.print("[CB2] ");
    _log.println(_pendingBuzzerReason);
    // Đưa gói xác nhận của từng lệnh vào hàng đợi ngay trước khi xử lý lệnh tiếp theo.
    _lastBuzzerStatusAttemptMs = millis() - 100;
    publishBuzzerStatus(millis());
}

void AgriGuardApp::publishBuzzerStatus(uint32_t nowMs) {
    if (!_mqtt.isConnected()) return;
    const uint32_t generation = _mqtt.connectionGeneration();
    if (generation != _lastConnectionGeneration) {
        // Khi MQTT vừa kết nối lại, ưu tiên gửi STATE_SYNC để đồng bộ trạng thái còi ngay.
        _lastConnectionGeneration = generation;
        if (!_pendingBuzzerReason) _pendingBuzzerReason = "STATE_SYNC";
        _lastBuzzerStatusAttemptMs = nowMs - 100;
    }
    if (!_pendingBuzzerReason &&
        nowMs - _lastBuzzerStatusMs < AppConfig::Timing::kBuzzerStatusIntervalMs) return;
    // Chặn gửi dồn quá nhanh (tối thiểu cách nhau 100 ms giữa các lần thử publish).
    if (nowMs - _lastBuzzerStatusAttemptMs < 100) return;
    _lastBuzzerStatusAttemptMs = nowMs;
    char payload[96];
    char correlation[40] = {};
    if (_pendingIssuedAtMs) {
        std::snprintf(
            correlation, sizeof(correlation), ",\"issuedAtMs\":%llu",
            static_cast<unsigned long long>(_pendingIssuedAtMs)
        );
    }
    std::snprintf(
        payload, sizeof(payload), "{\"ringing\":%s,\"reason\":\"%s\"%s}",
        _buzzerController.isRinging() ? "true" : "false",
        _pendingBuzzerReason ? _pendingBuzzerReason : "STATE_SYNC", correlation
    );
    if (_mqtt.publishJson(AppConfig::Topics::kStatusBuzzer, payload)) {
        _pendingBuzzerReason = nullptr;
        _pendingIssuedAtMs = 0;
        _lastBuzzerStatusMs = nowMs;
    }
}
