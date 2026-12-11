#pragma once

#include <stddef.h>
#include <stdint.h>

// Non-secret application constants shared across modules.
// Pin numbers below are provisional placeholders matching the CAD wiring draft;
// verify against the physical Vietduino ESP32 board before uploading!
namespace AppConfig {

constexpr unsigned long kSerialBaud = 115200UL;
constexpr unsigned long kLoopDelayMs = 10UL;

namespace Pins {
constexpr int kDhtPin = 17;     // Draft CAD: IO23 (Bảo xác nhận thực tế trước khi gán)
constexpr int kBuzzerPin = 25;  // Draft CAD: IO25 (Kiệt xác nhận thực tế trước khi gán)
constexpr int kServoPin = 26;   // Draft CAD: IO26 (Kiệt xác nhận thực tế trước khi gán)
constexpr int kServo2Pin = 14;  // Servo 2 test/dual-servo: IO14 (xác nhận thực tế trên Vietduino ESP32)
constexpr int kRainDoPin = 27;  // Draft CAD: IO27 (Kiệt xác nhận thực tế trước khi gán)
}  // namespace Pins

namespace Timing {
constexpr uint32_t kDhtReadIntervalMs = 2000UL;      // CB1: đọc DHT11 mỗi 2 giây
constexpr uint32_t kBuzzerMaxDurationMs = 3000UL;    // CB2: còi kêu tối đa 3 giây
constexpr uint32_t kBuzzerStatusIntervalMs = 2000UL; // Heartbeat, nhỏ hơn timeout UI 10s
constexpr uint32_t kRainWetDebounceMs = 500UL;       // NC1: ướt liên tục 0.5 giây -> đóng mái
constexpr uint32_t kRainDryDebounceMs = 30000UL;     // NC1: khô liên tục 30 giây -> mở mái
}  // namespace Timing

namespace Mqtt {
constexpr uint32_t kReconnectIntervalMs = 5000;
constexpr size_t kMaxPayloadBytes = 256;
constexpr size_t kMaxTopicBytes = 96;
constexpr uint32_t kMaxCommandTtlMs = 5000;
constexpr uint32_t kClockSkewToleranceMs = 1000;
constexpr uint64_t kEarliestEpochMs = 1704067200000ULL; // 2024-01-01 UTC
}  // namespace Mqtt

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
