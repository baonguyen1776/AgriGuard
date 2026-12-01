#include "controllers/RoofController.h"

RoofController::RoofController(RainSensor& rainSensor,
                               ServoActuator& servo,
                               uint32_t wetDebounceMs,
                               uint32_t dryDebounceMs,
                               int closedAngleDeg,
                               int openAngleDeg)
    : rainSensor_(rainSensor),
      servo_(servo),
      wetDebounceMs_(wetDebounceMs),
      dryDebounceMs_(dryDebounceMs),
      closedAngleDeg_(closedAngleDeg),
      openAngleDeg_(openAngleDeg) {}

void RoofController::begin() {
    // TODO (Kiệt - NC1): Đưa mái về trạng thái khởi động an toàn sau khi kiểm tra cơ khí.
}

bool RoofController::update(uint32_t nowMs) {
    // TODO (Kiệt - NC1): Theo dõi `rainSensor_.isWet()` bằng `nowMs`:
    // - Ướt liên tục >= `wetDebounceMs_` (500ms) -> đóng mái (`closedAngleDeg_`)
    // - Khô liên tục >= `dryDebounceMs_` (30000ms) -> mở mái (`openAngleDeg_`)
    (void)nowMs;
    (void)wetDebounceMs_;
    (void)dryDebounceMs_;
    (void)closedAngleDeg_;
    (void)openAngleDeg_;
    return false;
}
