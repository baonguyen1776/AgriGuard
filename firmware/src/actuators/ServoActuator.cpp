#include "actuators/ServoActuator.h"

#include <Arduino.h>

namespace {
constexpr uint32_t kFrequencyHz = 50;
constexpr uint8_t kResolutionBits = 16;
constexpr uint32_t kPeriodUs = 1000000 / kFrequencyHz;
constexpr uint32_t kMinPulseUs = 1000;
constexpr uint32_t kMaxPulseUs = 2000;
}  // namespace

ServoActuator::ServoActuator(int pin, int minAngleDeg, int maxAngleDeg)
    : pin_(pin), minAngleDeg_(minAngleDeg), maxAngleDeg_(maxAngleDeg) {}

void ServoActuator::begin() {
    commandedAngleDeg_ = -1;
    initialized_ = pin_ >= 0 && ledcAttach(pin_, kFrequencyHz, kResolutionBits);
}

bool ServoActuator::writeAngle(int angleDeg) {
    if (!initialized_) {
        return false;
    }
    if (angleDeg < minAngleDeg_) {
        angleDeg = minAngleDeg_;
    } else if (angleDeg > maxAngleDeg_) {
        angleDeg = maxAngleDeg_;
    }
    const uint32_t pulseUs = kMinPulseUs + (kMaxPulseUs - kMinPulseUs) * angleDeg / 180;
    const uint32_t duty = pulseUs * ((1UL << kResolutionBits) - 1) / kPeriodUs;
    if (!ledcWrite(pin_, duty)) {
        return false;
    }
    commandedAngleDeg_ = angleDeg;
    return true;
}
