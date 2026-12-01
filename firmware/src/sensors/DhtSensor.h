#pragma once

#include <stdint.h>

struct DhtReading {
    float temperatureC = 0.0f;
    float humidityPct = 0.0f;
    uint32_t readAtMs = 0;
    bool valid = false;
};

// [CB1 - Bảo phụ trách]
// Trách nhiệm duy nhất (SRP): Giao tiếp phần cứng DHT11 theo chu kỳ và kiểm tra giá trị hợp lệ.
class DhtSensor {
public:
    explicit DhtSensor(int pin, uint32_t intervalMs);

    void begin();
    // Trả về true khi vừa đến chu kỳ đọc mới (dữ liệu nằm trong `latest()`).
    bool poll(uint32_t nowMs);
    const DhtReading& latest() const { return latest_; }

private:
    int pin_;
    uint32_t intervalMs_;
    uint32_t lastPollMs_ = 0;
    DhtReading latest_{};
};
