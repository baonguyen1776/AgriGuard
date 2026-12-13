#pragma once

class ServoActuator {
public:
    explicit ServoActuator(int pin) : pin_(pin) {}
    bool begin();
    bool writeAngle(int angleDeg);
    int commandedAngle() const { return commandedAngleDeg_; }

private:
    int pin_;
    int commandedAngleDeg_ = -1;
    bool initialized_ = false;
};
