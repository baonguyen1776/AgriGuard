#include "comm/MqttService.h"

void MqttService::begin(MessageHandler handler, void* context) {
    handler_ = handler;
    context_ = context;
    // TODO (Nhóm): Nạp cấu hình từ `Secrets.h` (cục bộ), kết nối Wi-Fi và MQTT Broker,
    // đăng ký subscribe `AppConfig::Topics::kCmdBuzzer`.
}

void MqttService::update(uint32_t nowMs) {
    // TODO (Nhóm): Gọi `mqttClient.loop()` và tự kết nối lại không chặn luồng (non-blocking) khi rớt mạng.
    (void)nowMs;
}

bool MqttService::publishJson(const char* topic, const char* jsonPayload) {
    if (!connected_ || topic == nullptr || jsonPayload == nullptr) {
        return false;
    }
    // TODO (Nhóm): Gửi chuỗi JSON lên `topic` qua PubSubClient.
    return false;
}
