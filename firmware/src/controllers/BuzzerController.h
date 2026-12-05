#pragma once

#include <stdint.h>

#include "actuators/BuzzerActuator.h"

// [CB2 - Kiệt phụ trách]
class BuzzerController {
public:
    BuzzerController(BuzzerActuator& buzzer, uint32_t maxDurationMs);

    bool handleCommand(bool turnOn, uint32_t nowMs);
    bool update(uint32_t nowMs);
    bool isRinging() const { return buzzer_.isOn(); }

private:
    BuzzerActuator& buzzer_;
    uint32_t maxDurationMs_;
    uint32_t startedAtMs_ = 0;
};
