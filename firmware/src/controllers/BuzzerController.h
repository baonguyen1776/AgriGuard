#pragma once

#include <stdint.h>

#include "actuators/BuzzerActuator.h"

// [CB2 - Kiệt phụ trách]
// Trách nhiệm duy nhất (SRP): Quyết định bật/tắt còi không chặn luồng (tự dừng sau tối đa 3 giây,
// từ chối lệnh quá hạn) thông qua hợp thành `BuzzerActuator`.
class BuzzerController {
public:
    BuzzerController(BuzzerActuator& buzzer, uint32_t maxDurationMs);

    // Xử lý lệnh nhận từ MQTT; trả về true nếu lệnh hợp lệ và được thực thi.
    bool handleCommand(bool turnOn, uint32_t nowMs);
    // Gọi mỗi vòng lặp; trả về true nếu còi vừa tự động dừng do hết thời gian.
    bool update(uint32_t nowMs);
    bool isRinging() const { return buzzer_.isOn(); }

private:
    BuzzerActuator& buzzer_;
    uint32_t maxDurationMs_;
    uint32_t startedAtMs_ = 0;
};
