#include "actuators/BuzzerActuator.h"

#include <Arduino.h>

BuzzerActuator::BuzzerActuator(int pin, bool activeHigh)
    : pin_(pin), activeHigh_(activeHigh) {}

void BuzzerActuator::begin() {
    if (pin_ < 0) {
        return;
    }
    // TODO (Kiệt - CB2): Cấu hình `pinMode(pin_, OUTPUT)` và đưa còi về trạng thái tắt ban đầu.
}

void BuzzerActuator::setOn(bool on) {
    isOn_ = on;
    if (pin_ < 0) {
        return;
    }
    // TODO (Kiệt - CB2): Xuất tín hiệu ra `pin_` theo `activeHigh_`.
}
