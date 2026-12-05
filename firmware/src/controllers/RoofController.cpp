#include "controllers/RoofController.h"

RoofController::RoofController(RainSensor& rainSensor,
                               ServoActuator& servo,
                               uint32_t wetDebounceMs,
                               uint32_t dryDebounceMs,
                               int closedAngleDeg,
                               int openAngleDeg)
    : rainSensor_(rainSensor),
      servo_(servo),
      wetDebounceMs_(wetDebounceMs),
      dryDebounceMs_(dryDebounceMs),
      closedAngleDeg_(closedAngleDeg),
      openAngleDeg_(openAngleDeg) {}

void RoofController::begin() {
    isClosed_ = true;
    hasSample_ = false;
    servo_.writeAngle(closedAngleDeg_);
}

bool RoofController::update(uint32_t nowMs) {
    const bool wet = rainSensor_.isWet();
    if (!hasSample_ || wet != wasWet_) {
        hasSample_ = true;
        wasWet_ = wet;
        signalSinceMs_ = nowMs;
    }
    const uint32_t debounceMs = wet ? wetDebounceMs_ : dryDebounceMs_;
    if (wet == isClosed_ || (nowMs - signalSinceMs_) < debounceMs) {
        return false;
    }
    if (!servo_.writeAngle(wet ? closedAngleDeg_ : openAngleDeg_)) {
        return false;
    }
    isClosed_ = wet;
    return true;
}
