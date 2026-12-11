# CB1 — Giám sát nhiệt độ và độ ẩm (DHT11)

- **Người phụ trách:** Nguyễn Phương Gia Bảo
- **Trạng thái:** Đã triển khai phần mềm CB1; đã kiểm tra đọc cảm biến bằng mock và luồng Node-RED bằng dữ liệu mẫu. **Chưa xác nhận trên ESP32/DHT11 thật.** Xem điều kiện nạp/chạy trong [firmware/README.md](../../firmware/README.md).

## 1. Luồng xử lý (Input → Process → Output)

- **Input:** Tín hiệu số từ cảm biến **DHT11 MKE-S14**.
- **Process:**
  - **ESP32 (`firmware/src/sensors/DhtSensor.*`):** Đọc mỗi `2000ms` (không dùng `delay()`), kiểm tra `isnan()`, trả về `DhtReading` cho `AgriGuardApp` gửi JSON lên topic `agriguard/telemetry/dht11`.
  - **Node-RED (Tab `[Bảo] AgriGuard`):** `CB1 - Nhận nhiệt ẩm` nhận JSON trên `agriguard/telemetry/dht11` → `CB1 - Kiểm tra DHT` kiểm tra số đo và gắn `msg.receivedAt` → `CB1 - Hiển thị` cập nhật nhiệt/ẩm. `CB1 - TGian cập nhật` hiển thị thời điểm nhận; `CB1 - Quá hạn 10s` chờ **10 giây**, gia hạn khi có bản tin mới, rồi báo dữ liệu cũ.
- **Output:** Hiển thị nhiệt độ (°C), độ ẩm (%), thời điểm cập nhật gần nhất và trạng thái dữ liệu mới/cũ trên Dashboard (`temperature-value`, `humidnity-value`).

## 2. Điểm cần mở khi Vấn đáp & Kiểm thử lỗi

1. File `firmware/src/sensors/DhtSensor.cpp` (chu kỳ đọc 2s và lọc lỗi đọc cảm biến).
2. `firmware/src/app/AgriGuardApp.cpp` (chỗ đóng gói JSON gửi `MqttService`).
3. Các node CB1 trong tab `[Bảo] AgriGuard`, đặc biệt `CB1 - Kiểm tra DHT`, `CB1 - Quá hạn 10s` và `CB1 - Trạng thái dữ liệu`.
4. **Tình huống thử lỗi:** Rút dây tín hiệu DHT11 hoặc ngắt ESP32 quá 10 giây → xác nhận Dashboard hiện cảnh báo dữ liệu cũ thay vì đứng im số đo cũ như thật.

## 3. Điều kiện để nối phần cứng

- Firmware và Node-RED phải cùng dùng **`agriguard/telemetry/dht11`**, payload `{ "tempC": 30.5, "humPct": 72, "seq": 1 }`; không trộn với topic thử cũ `bao/dht11`.
- Chân tín hiệu DHT hiện cấu hình **GPIO14** theo Bảo xác nhận; kiểm tra đúng board và sơ đồ dây trước khi cấp điện. Các chân của Kiệt vẫn vô hiệu hóa (`-1`), chưa phải bản hoàn thiện CB2/NC1.
- `Secrets.h` cục bộ phải chứa cấu hình Wi-Fi/MQTT và CA tin cậy đúng với deployment; file tồn tại không có nghĩa giá trị đã hợp lệ.
- Build thành công chỉ xác nhận biên dịch, **không** xác nhận mạng, cảm biến, điện áp hay chân vật lý đúng.
