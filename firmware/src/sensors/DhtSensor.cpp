#include "sensors/DhtSensor.h"
#include <math.h>

DhtSensor::DhtSensor(int pin, uint32_t interval):
    _pin(pin),
    _interval(interval),
    _dht(static_cast<uint8_t>(pin >= 0 ? pin : 0), DHT11) {}

void DhtSensor::begin() {
    if (_pin < 0) return;
    _dht.begin();
}

bool DhtSensor::poll(uint32_t now) {
    if (_pin < 0) return false;
    // Kiểm tra chu kỳ
    if (now - _lastRead < _interval) return false;

    _lastRead = now;
    float temp = _dht.readTemperature();
    float hum = _dht.readHumidity();
    _latest.readAt = now;
   
    if (isnan(temp) || isnan(hum) || hum < 0 || hum > 100) {
        _latest.valid = false;
        return false;
    }
    _latest.temp = temp;
    _latest.hum = hum;
    _latest.seq++;
    _latest.valid = true;
    return true;
}
