#pragma once

#include <Arduino.h>

#include "actuators/BuzzerActuator.h"
#include "actuators/ServoActuator.h"
#include "comm/MqttService.h"
#include "controllers/BuzzerController.h"
#include "controllers/RoofController.h"
#include "sensors/DhtSensor.h"
#include "sensors/RainSensor.h"

// [Bộ điều phối trung tâm - Composition Root]
// Hợp thành (Composition) các cảm biến, cơ cấu chấp hành, bộ điều khiển và MQTT;
// không nhồi logic phần cứng vào `main.cpp`.
class AgriGuardApp {
public:
    explicit AgriGuardApp(Print& log);

    void begin();
    void update();

private:
    static void onMqttMessage(const char* topic, const uint8_t* payload, size_t length, void* ctx);
    void handleInboundMessage(const char* topic, const uint8_t* payload, size_t length);
    void publishBuzzerStatus(uint32_t nowMs);
    void updateRoof(uint32_t nowMs);
    void publishDhtReading(const DhtReading& reading);

    Print& log_;
    DhtSensor dhtSensor_;
    RainSensor rainSensor_;
    BuzzerActuator buzzerActuator_;
    ServoActuator servo1_;
    ServoActuator servo2_;
    BuzzerController buzzerController_;
    RoofController roofController_;
    MqttService mqtt_;
    const char* pendingBuzzerReason_ = nullptr;
    uint64_t pendingIssuedAtMs_ = 0;
    uint32_t lastRoofStatusMs_ = 0;
    uint32_t roofConnectionGeneration_ = 0;
    uint32_t roofSignalSinceMs_ = 0;
    bool roofStatusInitialized_ = false;
    bool roofStatusWet_ = false;
    bool roofPending_ = true;
    uint32_t lastBuzzerStatusMs_ = 0;
    uint32_t lastBuzzerStatusAttemptMs_ = 0;
    uint32_t lastConnectionGeneration_ = 0;
};
