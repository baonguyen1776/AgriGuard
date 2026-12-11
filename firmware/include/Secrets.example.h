#pragma once

#include <stdint.h>

// Copy file này thành `Secrets.h` (cùng thư mục `firmware/include/`) trên máy cá nhân.
// File `Secrets.h` đã được chặn bởi `.gitignore` — TUYỆT ĐỐI không đẩy mật khẩu thật lên Git.
namespace Secrets {

// Wi-Fi 2.4 GHz; cần DNS và NTP (UDP 123) để đồng bộ hạn lệnh và kiểm tra TLS.
constexpr const char* kWifiSsid = "YOUR_WIFI_SSID";
constexpr const char* kWifiPassword = "YOUR_WIFI_PASSWORD";

constexpr const char* kMqttHost = "your-deployment.emqxsl.com";
// TLS: dùng hostname (không thêm mqtts://), xác thực CA bundle tích hợp ESP32.
constexpr uint16_t kMqttPort = 8883;
constexpr const char* kMqttUsername = "YOUR_MQTT_USERNAME";
constexpr const char* kMqttPassword = "YOUR_MQTT_PASSWORD";
constexpr const char* kMqttClientId = "agriguard-esp32-main";

}  // namespace Secrets
