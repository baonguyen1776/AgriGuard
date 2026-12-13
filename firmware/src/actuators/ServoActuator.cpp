#include "actuators/ServoActuator.h"

#include <Arduino.h>

namespace {
constexpr uint32_t kFrequencyHz = 50;
constexpr uint8_t kResolutionBits = 16;
constexpr uint32_t kPeriodUs = 1000000 / kFrequencyHz;
constexpr uint32_t kMinPulseUs = 500;
constexpr uint32_t kMaxPulseUs = 2500;
}  // namespace

bool ServoActuator::begin() {
    if (!initialized_ && pin_ >= 0) {
        initialized_ = ledcAttach(pin_, kFrequencyHz, kResolutionBits);
    }
    return initialized_;
}

bool ServoActuator::writeAngle(int angleDeg) {
    if (!initialized_ || angleDeg < 0 || angleDeg > 180) return false;
    const uint32_t pulseUs = kMinPulseUs + ((kMaxPulseUs - kMinPulseUs) * angleDeg + 90) / 180;
    const uint32_t duty = (pulseUs * (1UL << kResolutionBits) + kPeriodUs / 2) / kPeriodUs;
    if (!ledcWrite(pin_, duty)) return false;
    commandedAngleDeg_ = angleDeg;
    return true;
}
