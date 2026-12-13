#include "controllers/RoofController.h"

#include "AppConfig.h"

RoofController::RoofController(RainSensor& rainSensor, ServoActuator& servo1, ServoActuator& servo2)
    : rainSensor_(rainSensor), servo1_(servo1), servo2_(servo2) {}

void RoofController::begin() {
    hasSample_ = false;
    ready_ = command(true);
}

bool RoofController::command(bool close) {
    using namespace AppConfig::Roof;
    if (!servo1_.begin() || !servo2_.begin()) return false;
    const int previous = servo1_.commandedAngle();
    if (!servo1_.writeAngle(close ? kServo1ClosedDeg : kServo1OpenDeg)) return false;
    if (!servo2_.writeAngle(close ? kServo2ClosedDeg : kServo2OpenDeg)) {
        // Restore the last pair if the second PWM write fails.
        if (previous >= 0) servo1_.writeAngle(previous);
        return false;
    }
    closed_ = close;
    return true;
}

bool RoofController::update(uint32_t nowMs) {
    const bool wet = rainSensor_.isWet();
    const bool changed = !hasSample_ || wet != wet_;
    if (changed) {
        hasSample_ = true;
        wet_ = wet;
        signalSinceMs_ = nowMs;
    }
    const uint32_t debounce = wet ? AppConfig::Timing::kRainWetDebounceMs
                                  : AppConfig::Timing::kRainDryDebounceMs;
    const bool targetClosed = nowMs - signalSinceMs_ >= debounce ? wet : closed_;
    if (ready_ && targetClosed == closed_) return changed;
    if (!ready_ && nowMs - lastRetryMs_ < 1000) return false;
    lastRetryMs_ = nowMs;
    ready_ = command(targetClosed);
    return ready_;
}
