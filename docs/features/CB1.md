# CB1 — Giám sát nhiệt độ và độ ẩm (DHT11)

- **Người phụ trách:** Nguyễn Phương Gia Bảo
- **Trạng thái:** Kế hoạch thiết kế *(điền tên hàm/node thực tế sau khi triển khai)*

## 1. Luồng xử lý (Input → Process → Output)

- **Input:** Tín hiệu số từ cảm biến **DHT11 MKE-S14**.
- **Process:**
  - **ESP32 (`firmware/src/sensors/DhtSensor.*`):** Đọc mỗi `2000ms` (không dùng `delay()`), kiểm tra `isnan()`, trả về `DhtReading` cho `AgriGuardApp` gửi JSON lên topic `agriguard/telemetry/dht11`.
  - **Node-RED (Tab `[Bảo] CB1 & NC6`):** Nhận gói tin MQTT, lưu mốc thời gian cập nhật, dùng bộ đếm kiểm tra nếu quá **10 giây** chưa có bản tin mới thì bật cờ cảnh báo dữ liệu cũ (*outdated data*).
- **Output:** Hiển thị nhiệt độ (°C), độ ẩm (%), thời điểm cập nhật gần nhất và trạng thái dữ liệu mới/cũ trên Dashboard (`temperature-value`, `humidnity-value`).

## 2. Điểm cần mở khi Vấn đáp & Kiểm thử lỗi

1. File `firmware/src/sensors/DhtSensor.cpp` (chu kỳ đọc 2s và lọc lỗi đọc cảm biến).
2. `firmware/src/app/AgriGuardApp.cpp` (chỗ đóng gói JSON gửi `MqttService`).
3. Node `mqtt in`, `function` kiểm tra quá hạn 10s và `ui-text` trên Node-RED Editor.
4. **Tình huống thử lỗi:** Rút dây tín hiệu DHT11 hoặc ngắt ESP32 quá 10 giây → xác nhận Dashboard hiện cảnh báo dữ liệu cũ thay vì đứng im số đo cũ như thật.
