#pragma once

#include <stdint.h>

// Copy to Secrets.h locally; never commit that private file.
// Keep the existing local Secrets.h and align these names manually if needed.
namespace Secrets {
constexpr const char* kWifiSsid = "";
constexpr const char* kWifiPassword = "";
constexpr const char* kMqttHost = "";
constexpr uint16_t kMqttPort = 8883;
constexpr const char* kMqttUsername = "";
constexpr const char* kMqttPassword = "";
constexpr const char* kMqttClientId = "agriguard-esp32-main";

// Paste the deployment's PUBLIC root CA PEM from EMQX Overview between the lines.
// This is not a client private key. Empty/missing CA disables networking safely.
constexpr const char* kMqttRootCa = R"PEM(
)PEM";
}  // namespace Secrets
