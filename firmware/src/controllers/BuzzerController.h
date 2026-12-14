#pragma once

#include <stddef.h>
#include <stdint.h>

#include "actuators/BuzzerActuator.h"

// [CB2 - Kiệt phụ trách]
class BuzzerController {
public:
    enum class CommandResult { Accepted, Invalid, Expired, TimeNotSynced };

    BuzzerController(BuzzerActuator& buzzer, uint32_t maxDurationMs);

    // Parse và kiểm tra lệnh trước khi đổi GPIO; thời gian do app truyền vào.
    CommandResult handleCommand(const uint8_t* payload, size_t length,
                                uint64_t nowEpochMs, uint32_t nowMs, uint64_t* issuedAtMs = nullptr);
    static const char* commandReason(CommandResult result);
    bool update(uint32_t nowMs);
    bool isRinging() const { return buzzer_.isOn(); }

private:
    bool applyCommand(bool turnOn, uint32_t nowMs);
    BuzzerActuator& buzzer_;
    uint32_t maxDurationMs_;
    uint32_t startedAtMs_ = 0;
};
