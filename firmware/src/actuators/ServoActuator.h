#pragma once

// [NC1 - Kiệt phụ trách]
// Trách nhiệm duy nhất (SRP): Xuất góc quay giới hạn an toàn tới Servo SG90.
class ServoActuator {
public:
    ServoActuator(int pin, int minAngleDeg, int maxAngleDeg);

    void begin();
    void writeAngle(int angleDeg);
    int commandedAngle() const { return commandedAngleDeg_; }

private:
    int pin_;
    int minAngleDeg_;
    int maxAngleDeg_;
    int commandedAngleDeg_ = 0;
};
