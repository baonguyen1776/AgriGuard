#pragma once

#include <stdint.h>

#include "actuators/ServoActuator.h"
#include "sensors/RainSensor.h"

// [NC1 - Kiệt phụ trách]
// Trách nhiệm duy nhất (SRP): Đánh giá thời gian duy trì tín hiệu mưa/khô (0.5s / 30s)
// và ra lệnh đóng/mở mái qua hợp thành `RainSensor` + `ServoActuator`.
class RoofController {
public:
    RoofController(RainSensor& rainSensor,
                   ServoActuator& servo,
                   uint32_t wetDebounceMs,
                   uint32_t dryDebounceMs,
                   int closedAngleDeg,
                   int openAngleDeg);

    void begin();
    // Trả về true nếu trạng thái mái vừa thay đổi để tầng điều phối gửi báo cáo MQTT.
    bool update(uint32_t nowMs);
    bool isClosed() const { return isClosed_; }
    int commandedAngle() const { return servo_.commandedAngle(); }

private:
    RainSensor& rainSensor_;
    ServoActuator& servo_;
    uint32_t wetDebounceMs_;
    uint32_t dryDebounceMs_;
    int closedAngleDeg_;
    int openAngleDeg_;
    bool isClosed_ = true;
    bool hasSample_ = false;
    bool wasWet_ = false;
    uint32_t signalSinceMs_ = 0;
};
