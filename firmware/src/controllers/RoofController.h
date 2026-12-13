#pragma once

#include <stdint.h>

#include "actuators/ServoActuator.h"
#include "sensors/RainSensor.h"

class RoofController {
public:
    RoofController(RainSensor& rainSensor, ServoActuator& servo1, ServoActuator& servo2);
    void begin();
    bool update(uint32_t nowMs);
    bool isClosed() const { return closed_; }
    bool isWet() const { return wet_; }
    bool ready() const { return ready_; }

private:
    bool command(bool close);

    RainSensor& rainSensor_;
    ServoActuator& servo1_;
    ServoActuator& servo2_;
    bool closed_ = true;
    bool ready_ = false;
    bool hasSample_ = false;
    bool wet_ = false;
    uint32_t signalSinceMs_ = 0;
    uint32_t lastRetryMs_ = 0;
};
