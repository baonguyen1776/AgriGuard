#include "actuators/ServoActuator.h"

ServoActuator::ServoActuator(int pin, int minAngleDeg, int maxAngleDeg)
    : pin_(pin), minAngleDeg_(minAngleDeg), maxAngleDeg_(maxAngleDeg) {}

void ServoActuator::begin() {
    if (pin_ < 0) {
        return;
    }
    // TODO (Kiệt - NC1): Khởi tạo thư viện Servo ESP32 (ví dụ ESP32Servo) trên `pin_`.
}

void ServoActuator::writeAngle(int angleDeg) {
    if (angleDeg < minAngleDeg_) {
        angleDeg = minAngleDeg_;
    } else if (angleDeg > maxAngleDeg_) {
        angleDeg = maxAngleDeg_;
    }
    commandedAngleDeg_ = angleDeg;

    if (pin_ < 0) {
        return;
    }
    // TODO (Kiệt - NC1): Xuất xung PWM tới Servo SG90 theo `commandedAngleDeg_`.
}
