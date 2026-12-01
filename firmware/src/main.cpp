#include <Arduino.h>

#include "AppConfig.h"
#include "app/AgriGuardApp.h"

AgriGuardApp app(Serial);

void setup() {
    Serial.begin(AppConfig::kSerialBaud);
    app.begin();
}

void loop() {
    app.update();
    delay(AppConfig::kLoopDelayMs);
}
