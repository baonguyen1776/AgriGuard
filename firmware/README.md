# Firmware ESP32 — Kiến trúc OOP phân tầng

Đây là khung mã nguồn (scaffold) C++/Arduino trên PlatformIO cho mạch **Vietduino ESP32**. Mọi lớp đều mới ở dạng khung sườn (stub) để từng thành viên tự triển khai phần mình phụ trách, chưa kết nối linh kiện thật.

## 1. Cấu trúc thư mục chuẩn OOP & chống xung đột Git

```text
firmware/
├── platformio.ini                    # Cấu hình build (-I include -I src)
├── include/
│   ├── AppConfig.h                   # Hằng số chung không bí mật (chu kỳ, góc mái, topic MQTT)
│   ├── Secrets.example.h             # Mẫu khai báo Wi-Fi/MQTT (được lưu trên Git)
│   └── Secrets.h                     # [Tự tạo ở máy cá nhân - Git đã chặn] Chứa mật khẩu thật
├── src/
│   ├── main.cpp                      # Điểm vào mỏng: chỉ gọi app.begin() và app.update()
│   ├── app/                          # [Tầng Điều phối - Dùng chung]
│   │   └── AgriGuardApp.h/.cpp       # Composition Root: ghép nối cảm biến, điều khiển và MQTT
│   ├── sensors/                      # [Tầng Input Hardware - SRP: chỉ đọc tín hiệu vật lý]
│   │   ├── DhtSensor.h/.cpp          # CB1 (Bảo): đọc DHT11 mỗi 2 giây, lọc giá trị lỗi
│   │   └── RainSensor.h/.cpp         # NC1 (Kiệt): đọc tín hiệu ướt/khô từ bo mưa
│   ├── actuators/                    # [Tầng Output Hardware - SRP: chỉ xuất chân GPIO/PWM]
│   │   ├── BuzzerActuator.h/.cpp     # CB2 (Kiệt): bật/tắt chân còi MKE-M03
│   │   └── ServoActuator.h/.cpp      # NC1 (Kiệt): xuất góc an toàn (0-50°) tới Servo SG90
│   ├── controllers/                  # [Tầng Nghiệp vụ Cục bộ - SRP: đếm millis(), ra quyết định]
│   │   ├── BuzzerController.h/.cpp   # CB2 (Kiệt): xét hạn lệnh, tự tắt còi sau tối đa 3 giây
│   │   └── RoofController.h/.cpp     # NC1 (Kiệt): ướt >= 0.5s đóng mái, khô >= 30s mở mái
│   └── comm/                         # [Tầng Giao tiếp - Dùng chung]
│       └── MqttService.h/.cpp        # Duy trì Wi-Fi/MQTT không chặn luồng, gửi/nhận JSON
└── lib/                              # Dành riêng cho thư viện bên thứ 3 tải rời (nếu có)
```

## 2. Nguyên tắc OOP / SOLID áp dụng

1. **Single Responsibility (SRP):**
   - Lớp `sensors/` và `actuators/` chỉ làm việc với chân phần cứng (`digitalRead`, PWM...), không chứa bộ đếm nghiệp vụ hay hàm gọi mạng.
   - Lớp `controllers/` giữ toàn bộ quy tắc thời gian (`millis()` không dùng `delay()` chặn luồng) và điều khiển thông qua tham chiếu tới sensor/actuator.
   - `MqttService` chỉ lo kết nối và truyền chuỗi JSON, không biết chi tiết phần cứng.
2. **Composition over Inheritance (Ưu tiên hợp thành):**
   - `AgriGuardApp` sở hữu các đối tượng con và truyền tham chiếu qua constructor (`RoofController` nhận `RainSensor&` và `ServoActuator&`). Không tạo cây kế thừa hay interface ảo dư thừa khi chỉ có 1 loại thiết bị cho mỗi vai trò.
3. **Tách biệt cấu hình & bí mật:**
   - Thông số kỹ thuật chung đặt tại `include/AppConfig.h`.
   - Mật khẩu Wi-Fi và tài khoản MQTT đặt trong `include/Secrets.h` (mỗi thành viên tự copy từ `Secrets.example.h`, tuyệt đối không commit).

## 3. Phân vùng file để Bảo và Kiệt không đụng nhau khi code

- **Bảo (CB1):** làm việc chính trong `src/sensors/DhtSensor.*` và phần gửi telemetry DHT11 tại `AgriGuardApp::update()`.
- **Kiệt (CB2, NC1):** làm việc chính trong `src/sensors/RainSensor.*`, `src/actuators/*`, `src/controllers/*` và nhánh xử lý lệnh còi/trạng thái mái.
- **Dùng chung:** thống nhất trước tên topic & JSON trong [mqtt-contract.md](../docs/mqtt-contract.md) rồi mới sửa `AppConfig.h` và `MqttService.*`.

## 4. Lệnh kiểm tra biên dịch

```bash
~/.platformio/penv/bin/pio run -d firmware
```

> **Lưu ý an toàn phần cứng:** Các chân GPIO trong `AppConfig.h` đang để `-1` (chưa kích hoạt). Trước khi nạp lên mạch thật, phải đối chiếu đúng sơ đồ chân Vietduino ESP32, mức điện áp (3.3V / 5V) và hành trình cơ khí của mái che.
