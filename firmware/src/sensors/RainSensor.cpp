#include "sensors/RainSensor.h"

#include <Arduino.h>

RainSensor::RainSensor(int doPin, bool activeLow)
    : doPin_(doPin), activeLow_(activeLow) {}

void RainSensor::begin() {
    if (doPin_ < 0) {
        return;
    }
    // TODO (Kiệt - NC1): Cấu hình `pinMode(doPin_, INPUT)` sau khi xác minh mạch bo xử lý mưa.
}

bool RainSensor::isWet() const {
    if (doPin_ < 0) {
        return false;
    }
    // TODO (Kiệt - NC1): Đọc `digitalRead(doPin_)` và đối chiếu mức logic activeLow_ thực tế.
    return false;
}
