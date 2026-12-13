#include "actuators/BuzzerActuator.h"

#include <Arduino.h>

BuzzerActuator::BuzzerActuator(int pin, bool activeHigh)
    : pin_(pin), activeHigh_(activeHigh) {}

void BuzzerActuator::begin() {
    isOn_ = false;
    if (pin_ < 0) {
        return;
    }
    digitalWrite(pin_, activeHigh_ ? LOW : HIGH);
    pinMode(pin_, OUTPUT);
}

void BuzzerActuator::setOn(bool on) {
    if (pin_ < 0) {
        isOn_ = false;
        return;
    }
    digitalWrite(pin_, on == activeHigh_ ? HIGH : LOW);
    isOn_ = on;
}
