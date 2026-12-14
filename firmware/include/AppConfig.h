#pragma once

#include <stddef.h>
#include <stdint.h>

namespace AppConfig {

constexpr unsigned long kSerialBaud = 115200UL;
constexpr unsigned long kLoopDelayMs = 10UL;

namespace Pins {
constexpr int kDhtPin = 17;
constexpr int kBuzzerPin = 25;
constexpr int kServo1Pin = 26;
constexpr int kServo2Pin = 14;
constexpr int kRainDoPin = 27;
}  // namespace Pins

namespace Timing {
constexpr uint32_t kDhtReadIntervalMs = 2000UL;      // CB1: đọc DHT11 mỗi 2 giây
constexpr uint32_t kBuzzerMaxDurationMs = 3000UL;    // CB2: còi kêu tối đa 3 giây
constexpr uint32_t kBuzzerStatusIntervalMs = 2000UL; // Heartbeat, nhỏ hơn timeout UI 10s
constexpr uint32_t kRoofStatusIntervalMs = 5000UL;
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
constexpr int kClosedAngleDeg = 0;
constexpr int kOpenAngleDeg = 50;
constexpr int kServo1ClosedDeg = 90;
constexpr int kServo2ClosedDeg = 90;
constexpr int kServo1OpenDeg = kServo1ClosedDeg + kOpenAngleDeg;
constexpr int kServo2OpenDeg = kServo2ClosedDeg - kOpenAngleDeg;
}  // namespace Roof

namespace Topics {
constexpr const char* kTelemetryDht = "agriguard/telemetry/dht11";
constexpr const char* kStatusRoof = "agriguard/status/roof";
constexpr const char* kStatusBuzzer = "agriguard/status/buzzer";
constexpr const char* kCmdBuzzer = "agriguard/cmd/buzzer";
}  // namespace Topics

}  // namespace AppConfig
