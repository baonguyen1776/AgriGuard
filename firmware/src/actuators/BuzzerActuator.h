#pragma once

// [CB2 - Kiệt phụ trách]
// Trách nhiệm duy nhất (SRP): Đóng/ngắt chân phần cứng còi MKE-M03 (không chứa bộ đếm thời gian).
class BuzzerActuator {
public:
    explicit BuzzerActuator(int pin, bool activeHigh = true);

    void begin();
    void setOn(bool on);
    bool isOn() const { return isOn_; }

private:
    int pin_;
    bool activeHigh_;
    bool isOn_ = false;
};
