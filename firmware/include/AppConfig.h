#pragma once

#include <stdint.h>

// Non-secret application constants shared across modules.
// Pin numbers below are provisional placeholders matching the CAD wiring draft;
// verify against the physical Vietduino ESP32 board before uploading!
namespace AppConfig {

constexpr unsigned long kSerialBaud = 115200UL;
constexpr unsigned long kLoopDelayMs = 10UL;

namespace Pins {
constexpr int kDhtPin = 27;
constexpr int kBuzzerPin = -1;  // Draft CAD: IO25 (Kiệt xác nhận thực tế trước khi gán)
constexpr int kServoPin = -1;   // Draft CAD: IO26 (Kiệt xác nhận thực tế trước khi gán)
constexpr int kRainDoPin = -1;  // Draft CAD: IO27 (Kiệt xác nhận thực tế trước khi gán)

constexpr bool arePinsUnique() {
    const int p[] = {kDhtPin, kBuzzerPin, kServoPin, kRainDoPin};
    for (int i = 0; i < 4; ++i) {
        if (p[i] < 0) continue;
        for (int j = i + 1; j < 4; ++j) {
            if (p[i] == p[j]) return false;
        }
    }
    return true;
}

static_assert(arePinsUnique(), "Error: co 2 thiet bi dang khi bao TRUNG chan");
}  // namespace Pins

namespace Timing {
constexpr uint32_t kDhtReadIntervalMs = 2000UL;      // CB1: đọc DHT11 mỗi 2 giây
constexpr uint32_t kBuzzerMaxDurationMs = 3000UL;    // CB2: còi kêu tối đa 3 giây
constexpr uint32_t kRainWetDebounceMs = 500UL;       // NC1: ướt liên tục 0.5 giây -> đóng mái
constexpr uint32_t kRainDryDebounceMs = 30000UL;     // NC1: khô liên tục 30 giây -> mở mái
}  // namespace Timing

namespace Roof {
constexpr int kOpenAngleDeg = 50;   // NC1: hành trình dự kiến 0-50 độ
constexpr int kClosedAngleDeg = 0;
}  // namespace Roof

namespace Topics {
constexpr const char* kTelemetryDht = "agriguard/telemetry/dht11";
constexpr const char* kStatusRoof = "agriguard/status/roof";
constexpr const char* kStatusBuzzer = "agriguard/status/buzzer";
constexpr const char* kCmdBuzzer = "agriguard/cmd/buzzer";
}  // namespace Topics

}  // namespace AppConfig
