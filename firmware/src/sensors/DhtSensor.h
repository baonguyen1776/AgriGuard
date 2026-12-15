#pragma once

#include <stdint.h>
#include <DHT.h>

/**
 * @brief Cấu trúc lưu trữ nhiệt độ, độ ẩm từ cảm biến DHT11.
 */
struct DhtReading {
    float temp = 0.0f;    ///< Nhiệt độ
    float hum = 0.0f;     ///< Độ ẩm
    uint32_t readAt = 0;  ///< Thời điểm đọc dữ liệu
    uint32_t seq = 0;     ///< Số thứ tự của các lần đọc hợp lệ
    bool valid = false;   
};

/**
 * @brief Đọc cảm biến nhiệt độ, độ ẩm DHT11 theo chu kỳ không chặn luồng.
 */
class DhtSensor {
private:
    int _pin;                  ///< Chân GPIO nối dây tín hiệu DHT11
    uint32_t _interval;        ///< Khoảng thời gian giữa hai lần đọc
    uint32_t _lastRead = 0;    ///< Thời điểm đọc gần nhất
    DHT _dht;                  ///< Đối tượng DHT của thư viện
    DhtReading _latest{};      ///< Lưu kết quả đọc gần nhất

public:
    /**
     * @brief Constructor.
     * @param pin Chân kết nối
     * @param interval Chu kỳ đọc cảm biến
     */
    DhtSensor(int pin, uint32_t interval);

    /**
     * @brief Hàm khởi tạo
     */
    void begin();

    /**
     * @brief Thăm dò cảm biến
     * @param now Thời gian hệ thống hiện tại
     * @return true nếu đã đủ chu kỳ và đọc được mẫu hợp lệ mới; false nếu chưa tới kỳ hoặc cảm biến lỗi (NaN / ngoài [0, 100]).
     */
    bool poll(uint32_t now);

    /**
     * @brief Lấy tham chiếu tới mẫu đo gần nhất
     * @return Tham chiếu const tới struct DhtReading mới nhất
     */
    const DhtReading& latest() const { return _latest; }
};
