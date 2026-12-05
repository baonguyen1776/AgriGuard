#include "controllers/BuzzerController.h"

BuzzerController::BuzzerController(BuzzerActuator& buzzer, uint32_t maxDurationMs)
    : buzzer_(buzzer), maxDurationMs_(maxDurationMs) {}

bool BuzzerController::handleCommand(bool turnOn, uint32_t nowMs) {
    if (!turnOn) {
        buzzer_.setOn(false);
        return true;
    }
    // ON lặp không kéo dài chu kỳ đang kêu.
    if (buzzer_.isOn()) {
        return true;
    }
    buzzer_.setOn(true);
    if (!buzzer_.isOn()) {
        return false;
    }
    startedAtMs_ = nowMs;
    return true;
}

bool BuzzerController::update(uint32_t nowMs) {
    if (!buzzer_.isOn()) {
        return false;
    }
    if ((nowMs - startedAtMs_) >= maxDurationMs_) {
        buzzer_.setOn(false);
        return true;
    }
    return false;
}
