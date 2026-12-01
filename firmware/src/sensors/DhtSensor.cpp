#include "sensors/DhtSensor.h"

DhtSensor::DhtSensor(int pin, uint32_t intervalMs)
    : pin_(pin), intervalMs_(intervalMs) {}

void DhtSensor::begin() {
    if (pin_ < 0) {
        return;
    }
    // TODO (Bảo - CB1): Khởi tạo thư viện DHT11 trên `pin_`.
}

bool DhtSensor::poll(uint32_t nowMs) {
    if (pin_ < 0 || (nowMs - lastPollMs_) < intervalMs_) {
        return false;
    }
    lastPollMs_ = nowMs;

    // TODO (Bảo - CB1): Đọc nhiệt độ & độ ẩm từ DHT11, kiểm tra `isnan()`,
    // cập nhật `latest_.temperatureC`, `latest_.humidityPct`, `latest_.readAtMs = nowMs`, `latest_.valid`.
    latest_.readAtMs = nowMs;
    latest_.valid = false;
    return false;
}
