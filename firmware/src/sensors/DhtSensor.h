#pragma once

#include <stdint.h>
#include <DHT.h>

struct DhtReading {
    float temp = 0.0f;
    float hum = 0.0f;
    uint32_t readAt = 0;
    uint32_t seq = 0;
    bool valid = false;
};

class DhtSensor {
private:
    int _pin;
    uint32_t _interval;
    uint32_t _lastRead = 0;
    DHT _dht;
    DhtReading _latest{};

public:
    DhtSensor(int pin, uint32_t interval);
    void begin();
    bool poll(uint32_t now);
    const DhtReading& latest() const { return _latest; }
};
