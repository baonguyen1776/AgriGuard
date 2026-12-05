#include "sensors/RainSensor.h"

#include <Arduino.h>

RainSensor::RainSensor(int doPin, bool activeLow)
    : doPin_(doPin), activeLow_(activeLow) {}

void RainSensor::begin() {
    if (doPin_ < 0) {
        return;
    }
    pinMode(doPin_, INPUT);
}

bool RainSensor::isWet() const {
    if (doPin_ < 0) {
        return true;
    }
    return digitalRead(doPin_) == (activeLow_ ? LOW : HIGH);
}
