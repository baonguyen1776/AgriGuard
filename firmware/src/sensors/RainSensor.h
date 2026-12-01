#pragma once

// [NC1 - Kiệt phụ trách]
// Trách nhiệm duy nhất (SRP): Đọc trạng thái ướt/khô từ mạch xử lý cảm biến mưa.
class RainSensor {
public:
    explicit RainSensor(int doPin, bool activeLow = true);

    void begin();
    bool isWet() const;

private:
    int doPin_;
    bool activeLow_;
};
