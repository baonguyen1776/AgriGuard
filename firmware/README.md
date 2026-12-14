# Firmware ESP32 — Kiến trúc OOP phân tầng

Mã C++/Arduino trên PlatformIO cho mạch **Vietduino ESP32**. Bản tích hợp đã ghép **CB1** đọc DHT11, **CB2/NC1** điều khiển còi và hai servo của Kiệt, cùng giao tiếp Wi-Fi/MQTT TLS bằng ESP-IDF. Việc ghép mã không phải xác nhận đọc, kết nối mạng hoặc chạy đúng trên linh kiện thật.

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
│   │   └── ServoActuator.h/.cpp      # NC1 (Kiệt): xuất PWM cho hai servo, hành trình mái 50°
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
   - `AgriGuardApp` sở hữu các đối tượng con và truyền tham chiếu qua constructor (`RoofController` nhận `RainSensor&` và hai `ServoActuator&`). Không tạo cây kế thừa hay interface ảo dư thừa khi chỉ có 1 loại thiết bị cho mỗi vai trò.
3. **Tách biệt cấu hình & bí mật:**
   - Thông số kỹ thuật chung đặt tại `include/AppConfig.h`.
   - Mật khẩu Wi-Fi và tài khoản MQTT đặt trong `include/Secrets.h` (mỗi thành viên tự copy từ `Secrets.example.h`, tuyệt đối không commit).

## 3. Phân vùng file để Bảo và Kiệt không đụng nhau khi code

- **Bảo (CB1):** làm việc chính trong `src/sensors/DhtSensor.*` và `AgriGuardApp::publishDhtReading()`, được gọi từ `update()`.
- **Kiệt (CB2, NC1):** làm việc chính trong `src/sensors/RainSensor.*`, `src/actuators/*`, `src/controllers/*` và nhánh xử lý lệnh còi/trạng thái mái.
- **Dùng chung:** thống nhất trước tên topic & JSON trong [mqtt-contract.md](../docs/mqtt-contract.md) rồi mới sửa `AppConfig.h` và `MqttService.*`.

## 4. Lệnh kiểm tra biên dịch

```bash
~/.platformio/penv/bin/pio run -d firmware
```

> **Lưu ý an toàn phần cứng:** Bản tích hợp dùng mapping của `main`/Kiệt đã được người dùng chọn: **DHT11 → GPIO17; còi → GPIO25; servo 1 → GPIO26; servo 2 → GPIO14; mưa DO → GPIO27**, khớp `include/AppConfig.h`. Mapping CB1 cũ dùng GPIO14 đã hết hiệu lực; **không để DHT11 và servo 2 cùng nối GPIO14**. Các chân thiết bị đã được bật trong mã, nhưng trước khi nạp vẫn phải đối chiếu đúng board Vietduino ESP32, nguồn/điện áp, cơ cấu servo và dây thực tế; `esp32dev` không phải bằng chứng phần cứng đã được xác nhận.

## 5. Chuẩn bị bản tích hợp trước khi nạp

1. **Cấu hình cục bộ:** dùng `include/Secrets.example.h` làm mẫu để đối chiếu `include/Secrets.h` của chính mình. Không ghi đè cấu hình đã có hoặc gửi/chụp giá trị thật. Firmware không đọc được `node-red/.env`.
2. **Wi-Fi:** điền SSID/mật khẩu của mạng mà ESP32 sẽ dùng (ESP32 cổ điển cần Wi-Fi 2.4GHz), cùng host MQTT, username/password, cổng TLS `8883`. Client ID ESP32 phải khác Node-RED (`agriguard-esp32-main` so với `agriguard-nodered-bao`).
3. **TLS:** `MqttService` dùng ESP-IDF MQTT với CA bundle tích hợp qua `esp_crt_bundle_attach`, không dùng PubSubClient hoặc yêu cầu PEM trong `Secrets::kMqttRootCa`. Giữ xác minh chứng chỉ; không dùng `setInsecure()`. Mạng cần DNS/NTP để đồng hồ hợp lệ cho TLS và kiểm tra hạn lệnh. Cấu hình cục bộ thiếu hoặc còn placeholder sẽ không khởi động kết nối.
4. **DHT11 MKE-S14:** chân **SIG → GPIO17**, **GND → GND chung**; kiểm tra nhãn nguồn và điện áp theo đúng module/shield trước khi cắm. Không suy diễn nguồn của module từ thông số cảm biến DHT11 rời. [Trang MKE-S14](https://hshop.vn/cam-bien-do-am-nhiet-do-mke-s14-dht11-temperature-humidity-sensor) ghi nguồn module 5VDC và giao tiếp TTL3.3/5V; không đưa tín hiệu 5V trực tiếp vào GPIO ESP32 nếu chưa xác nhận mức logic.
5. **Hợp đồng:** firmware gửi `agriguard/telemetry/dht11`, JSON `{ "tempC": 30.5, "humPct": 72, "seq": 1 }`, không retain. Node-RED phải subscribe đúng topic này, không phải topic thử cũ `bao/dht11`.
6. **Node-RED:** khởi động bằng `cd node-red && npm start`, import bản export của Bảo nếu cần; xác nhận nhánh CB1 → NC6 → danh sách Dashboard. Kiểm tra trạng thái nối/tạm ngắt của HTTP Pushsafer trước khi chạy dữ liệu thật; bật gửi tự động chỉ khi chủ động chấp nhận sử dụng quota.

### Kiểm tra trên phần cứng sau khi đã xác nhận cấu hình và dây

```bash
~/.platformio/penv/bin/pio run -d firmware -t upload
~/.platformio/penv/bin/pio device monitor -d firmware -b 115200
```

- Nạp chỉ sau khi chọn đúng cổng USB/board; các lệnh trên chưa được thực hiện trên thiết bị trong giai đoạn kiểm tra phần mềm.
- DHT gửi bản tin hợp lệ mỗi khoảng 2 giây; Dashboard hiện nhiệt/ẩm và cập nhật thời gian nhận. Mạng mất thì không xếp hàng phát lại số đo cũ như số đo mới.
- Rút tín hiệu DHT hoặc ngắt ESP32: sau hơn 10 giây từ mẫu hợp lệ cuối, UI phải hiện dữ liệu quá hạn. Cắm lại và xác nhận UI hồi phục.
- NC6 chỉ gọi Pushsafer khi đường HTTP được nối và qua được cooldown; không cần thử gửi thật lặp lại vì đã xác nhận iPhone nhận trong kiểm tra luồng mẫu.

### Giới hạn xác nhận

Build và kiểm thử offline không xác nhận SSID/mật khẩu thật đúng, chuỗi chứng chỉ broker được CA bundle tin cậy, thiết bị đã được cấp quyền broker, Wi-Fi tại lớp có hoạt động hay linh kiện đấu đúng chân. `Secrets.h` tồn tại cũng không phải bằng chứng cấu hình hợp lệ. Bản tích hợp có mã CB2/NC1 không đồng nghĩa đã nghiệm thu phần cứng; trạng thái kiểm thử NC4/NC5/NC8/NC9 cần đối chiếu riêng theo từng chức năng.

Nguồn kỹ thuật: [EMQX ESP32 TLS](https://docs.emqx.com/en/cloud/latest/connect_to_deployments/esp32.html), [ESP-IDF MQTT](https://docs.espressif.com/projects/esp-idf/en/stable/esp32/api-reference/protocols/mqtt.html).
