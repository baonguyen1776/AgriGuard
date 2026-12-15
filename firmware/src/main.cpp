#include <Arduino.h>

#include "AppConfig.h"
#include "app/AgriGuardApp.h"

AgriGuardApp app(Serial);  ///< Thực thể điều phối toàn hệ thống, xuất log qua cổng Serial.

/**
 * @brief Hàm khởi tạo chạy một lần khi ESP32 cấp nguồn hoặc reset.
 */
void setup() {
    Serial.begin(AppConfig::kSerialBaud);
    app.begin();
}

/**
 * @brief Vòng lặp chính chạy liên tục trên nhân Arduino của ESP32.
 * @note Nghỉ ngắn 10 ms mỗi lượt để nhường CPU cho các tác vụ Wi-Fi/MQTT nền.
 */
void loop() {
    app.update();
    delay(AppConfig::kLoopDelayMs);
}
