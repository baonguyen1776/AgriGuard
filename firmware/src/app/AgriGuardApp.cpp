#include "app/AgriGuardApp.h"

#include "AppConfig.h"

#include <cmath>
#include <cstdio>
#include <cstring>

namespace {
// Omit the timestamp until SNTP has synchronized the ESP32 clock.
void measurementTime(char (&field)[40], uint64_t measuredAtMs) {
    if (measuredAtMs) {
        std::snprintf(field, sizeof(field), ",\"measuredAtMs\":%llu",
                      static_cast<unsigned long long>(measuredAtMs));
    }
}
}  // namespace

AgriGuardApp::AgriGuardApp(Print& log)
    : log_(log),
      dhtSensor_(AppConfig::Pins::kDhtPin, AppConfig::Timing::kDhtReadIntervalMs),
      rainSensor_(AppConfig::Pins::kRainDoPin),
      buzzerActuator_(AppConfig::Pins::kBuzzerPin),
      servo1_(AppConfig::Pins::kServo1Pin),
      servo2_(AppConfig::Pins::kServo2Pin),
      buzzerController_(buzzerActuator_, AppConfig::Timing::kBuzzerMaxDurationMs),
      roofController_(rainSensor_, servo1_, servo2_),
      mqtt_(log) {}

void AgriGuardApp::begin() {
    dhtSensor_.begin();
    rainSensor_.begin();
    buzzerActuator_.begin();
    roofController_.begin();
    if (!roofController_.ready()) log_.println("[NC1] Servo initialization failed, retrying.");
    mqtt_.begin(&AgriGuardApp::onMqttMessage, this);

    log_.println("AgriGuard started.");
}

void AgriGuardApp::update() {
    const uint32_t nowMs = millis();

    // Check the local deadline before handling network commands, including repeat ON.
    if (buzzerController_.update(nowMs)) {
        pendingIssuedAtMs_ = 0;
        pendingBuzzerReason_ = "AUTO_OFF";
        lastBuzzerStatusAttemptMs_ = nowMs - 100;
        publishBuzzerStatus(nowMs);
        log_.println("[CB2] AUTO_OFF");
    }
    mqtt_.update(nowMs);

    updateRoof(nowMs);
    publishBuzzerStatus(millis());
    if (dhtSensor_.poll(nowMs)) publishDhtReading(dhtSensor_.latest());
}

void AgriGuardApp::publishDhtReading(const DhtReading& reading) {
    if (!reading.valid || !std::isfinite(reading.temp) || !std::isfinite(reading.hum)) return;
    char timestamp[40] = {};
    measurementTime(timestamp, mqtt_.unixTimeMs());
    char payload[128];
    const int length = std::snprintf(payload, sizeof(payload),
        "{\"tempC\":%.1f,\"humPct\":%.1f,\"seq\":%lu%s}",
        reading.temp, reading.hum, static_cast<unsigned long>(reading.seq), timestamp);
    if (length > 0 && static_cast<size_t>(length) < sizeof(payload)) {
        mqtt_.publishJson(AppConfig::Topics::kTelemetryDht, payload);
    }
}

void AgriGuardApp::updateRoof(uint32_t nowMs) {
    const bool wasReady = roofController_.ready();
    const bool wasClosed = roofController_.isClosed();
    const bool updated = roofController_.update(nowMs);
    if (!roofController_.ready()) {
        if (wasReady) log_.println("[NC1] Servo PWM failed, suspending roof status.");
        return;
    }
    // Keep sampling the raw input in RoofController. Only debounce rain-only reports,
    // including the isWet value in heartbeats during chatter.
    const bool closed = roofController_.isClosed();
    const bool wet = roofController_.isWet();
    if (updated) roofSignalSinceMs_ = nowMs;
    const bool changed = !roofStatusInitialized_ || !wasReady || closed != wasClosed ||
        (wet != roofStatusWet_ && nowMs - roofSignalSinceMs_ >= AppConfig::Timing::kRainStatusDebounceMs);
    if (changed) {
        roofStatusInitialized_ = true;
        roofStatusWet_ = wet;
        roofPending_ = true;
    }
    const uint32_t generation = mqtt_.connectionGeneration();
    const bool due = roofPending_ || generation != roofConnectionGeneration_ ||
                     nowMs - lastRoofStatusMs_ >= AppConfig::Timing::kRoofStatusIntervalMs;
    if (!changed && !(mqtt_.isConnected() && due)) return;

    char timestamp[40] = {};
    measurementTime(timestamp, mqtt_.unixTimeMs());
    char payload[160];
    std::snprintf(payload, sizeof(payload),
        "{\"state\":\"%s\",\"commandedAngleDeg\":%d,\"servo1AngleDeg\":%d,\"servo2AngleDeg\":%d,\"isWet\":%s%s}",
        closed ? "CLOSED" : "OPEN",
        closed ? AppConfig::Roof::kClosedAngleDeg : AppConfig::Roof::kOpenAngleDeg,
        servo1_.commandedAngle(), servo2_.commandedAngle(), roofStatusWet_ ? "true" : "false",
        timestamp);
    if (changed) {
        log_.print("[NC1] ");
        log_.println(payload);
    }
    if (mqtt_.isConnected() && mqtt_.publishJson(AppConfig::Topics::kStatusRoof, payload)) {
        roofPending_ = false;
        roofConnectionGeneration_ = generation;
        lastRoofStatusMs_ = nowMs;
    }
}

void AgriGuardApp::onMqttMessage(const char* topic, const uint8_t* payload, size_t length, void* ctx) {
    if (ctx != nullptr) {
        static_cast<AgriGuardApp*>(ctx)->handleInboundMessage(topic, payload, length);
    }
}

void AgriGuardApp::handleInboundMessage(const char* topic, const uint8_t* payload, size_t length) {
    if (!topic || std::strcmp(topic, AppConfig::Topics::kCmdBuzzer) != 0) return;
    const auto result = buzzerController_.handleCommand(payload, length, mqtt_.unixTimeMs(), millis(),
                                                        &pendingIssuedAtMs_);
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
    char correlation[40] = {};
    if (pendingIssuedAtMs_) {
        std::snprintf(correlation, sizeof(correlation), ",\"issuedAtMs\":%llu",
                      static_cast<unsigned long long>(pendingIssuedAtMs_));
    }
    std::snprintf(payload, sizeof(payload), "{\"ringing\":%s,\"reason\":\"%s\"%s}",
                  buzzerController_.isRinging() ? "true" : "false",
                  pendingBuzzerReason_ ? pendingBuzzerReason_ : "STATE_SYNC", correlation);
    if (mqtt_.publishJson(AppConfig::Topics::kStatusBuzzer, payload)) {
        pendingBuzzerReason_ = nullptr;
        pendingIssuedAtMs_ = 0;
        lastBuzzerStatusMs_ = nowMs;
    }
}
