#include "controllers/BuzzerController.h"

BuzzerController::BuzzerController(BuzzerActuator& buzzer, uint32_t maxDurationMs)
    : buzzer_(buzzer), maxDurationMs_(maxDurationMs) {}

bool BuzzerController::handleCommand(bool turnOn, uint32_t nowMs) {
    // TODO (Kiệt - CB2): Kiểm tra timestamp hết hạn của lệnh từ MQTT trước khi chấp nhận;
    // bật/tắt `buzzer_` và lưu `startedAtMs_ = nowMs` để đếm ngược tối đa 3 giây.
    (void)turnOn;
    (void)nowMs;
    return false;
}

bool BuzzerController::update(uint32_t nowMs) {
    if (!buzzer_.isOn()) {
        return false;
    }
    if ((nowMs - startedAtMs_) >= maxDurationMs_) {
        buzzer_.setOn(false);
        return true;
    }
    return false;
}
