#pragma once

#include <stddef.h>
#include <stdint.h>

/**
 * @brief Hằng số cấu hình phần cứng, thời gian, MQTT và topic dùng chung.
 */
namespace AppConfig {

constexpr unsigned long kSerialBaud = 115200UL;  ///< Tốc độ baud cổng Serial debug.
constexpr unsigned long kLoopDelayMs = 10UL;     ///< Thời gian nghỉ mỗi vòng loop() (ms).

/**
 * @brief Cấu hình chân kết nối các cảm biến trên ESP32
 */
namespace Pins {
constexpr int kDhtPin = 17;      ///< Chân tín hiệu cảm biến DHT11 (CB1).
constexpr int kBuzzerPin = 25;   ///< Chân điều khiển còi MKE-M03 (CB2).
constexpr int kServo1Pin = 26;   ///< Chân PWM Servo SG90 thứ nhất (NC1).
constexpr int kServo2Pin = 14;   ///< Chân PWM Servo SG90 thứ hai (NC1).
constexpr int kRainDoPin = 27;   ///< Chân đọc ngõ ra số (DO) cảm biến mưa (NC1).
}  // namespace Pins

/**
 * @brief Các mốc thời gian phục vụ lấy mẫu, lọc nhiễu và giới hạn an toàn không chặn luồng.
 */
namespace Timing {
constexpr uint32_t kDhtReadIntervalMs = 2000UL;       ///< CB1: chu kỳ đọc cảm biến DHT11
constexpr uint32_t kBuzzerMaxDurationMs = 3000UL;     ///< CB2: thời gian kêu tối đa của còi trước
constexpr uint32_t kBuzzerStatusIntervalMs = 2000UL;  ///< CB2: chu kỳ gửi heartbeat trạng thái còi
constexpr uint32_t kRoofStatusIntervalMs = 5000UL;    ///< NC1: chu kỳ gửi heartbeat trạng thái mái
constexpr uint32_t kRainStatusDebounceMs = 250UL;     ///< NC1: lọc nhiễu Wet/Dry 250 ms trước khi báo qua MQTT
constexpr uint32_t kRainWetDebounceMs = 500UL;        ///< NC1: ướt liên tục 0.5 giây mới đóng mái
constexpr uint32_t kRainDryDebounceMs = 30000UL;      ///< NC1: khô liên tục 30 giây mới mở mái
}  // namespace Timing

/**
 * @brief Tham số giao thức, kích thước gói tin và đồng bộ thời gian cho MQTT
 */
namespace Mqtt {
constexpr uint32_t kReconnectIntervalMs = 5000;        ///< Thời gian chờ trước khi thử kết nối lại MQTT
constexpr size_t kMaxPayloadBytes = 256;               ///< Kích thước tối đa của payload JSON MQTT
constexpr size_t kMaxTopicBytes = 96;                  ///< Độ dài tối đa của tên topic MQTT
constexpr uint32_t kMaxCommandTtlMs = 5000;            ///< Thời hạn hiệu lực tối đa của lệnh từ web
constexpr uint32_t kClockSkewToleranceMs = 1000;       ///< Sai lệch đồng hồ tối đa cho phép giữa Node-RED và ESP32
constexpr uint64_t kEarliestEpochMs = 1704067200000ULL;///< Mốc 2024-01-01 UTC dùng để xác nhận đồng hồ đã đồng bộ NTP.
}  // namespace Mqtt

/**
 * @brief Góc quay danh định và góc vật lý tương ứng cho hai servo mái che.
 */
namespace Roof {
constexpr int kClosedAngleDeg = 0;                             ///< Góc lệnh khi mái đóng
constexpr int kOpenAngleDeg = 50;                              ///< Góc lệnh khi mái mở
constexpr int kServo1ClosedDeg = 90;                           ///< Góc servo 1 tại vị trí đóng
constexpr int kServo2ClosedDeg = 90;                           ///< Góc servo 2 tại vị trí đóng
constexpr int kServo1OpenDeg = kServo1ClosedDeg + kOpenAngleDeg;  ///< Góc servo 1 khi mở (140°)
constexpr int kServo2OpenDeg = kServo2ClosedDeg - kOpenAngleDeg;  ///< Góc servo 2 khi mở (40°)
}  // namespace Roof

/**
 * @brief Danh sách các MQTT topic chuẩn hóa giữa ESP32 và Node-RED
 */
namespace Topics {
constexpr const char* kTelemetryDht = "agriguard/telemetry/dht11";
constexpr const char* kStatusRoof = "agriguard/status/roof";
constexpr const char* kStatusBuzzer = "agriguard/status/buzzer";
constexpr const char* kCmdBuzzer = "agriguard/cmd/buzzer";
}  // namespace Topics

}  // namespace AppConfig
