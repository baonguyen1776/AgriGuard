#pragma once

#include <stdint.h>

// Copy file này thành `Secrets.h` (cùng thư mục `firmware/include/`) trên máy cá nhân.
// File `Secrets.h` đã được chặn bởi `.gitignore` — TUYỆT ĐỐI không đẩy mật khẩu thật lên Git.
namespace Secrets {

constexpr const char* kWifiSsid = "YOUR_WIFI_SSID";
constexpr const char* kWifiPassword = "YOUR_WIFI_PASSWORD";

constexpr const char* kMqttHost = "your-broker.s1.eu.hivemq.cloud";
constexpr uint16_t kMqttPort = 8883;
constexpr const char* kMqttUsername = "YOUR_MQTT_USERNAME";
constexpr const char* kMqttPassword = "YOUR_MQTT_PASSWORD";
constexpr const char* kMqttClientId = "agriguard-esp32-main";

}  // namespace Secrets
