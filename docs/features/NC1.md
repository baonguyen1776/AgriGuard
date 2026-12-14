# NC1 — Tự động đóng/mở mái theo cảm biến mưa (Rain Sensor + SG90)

- **Người phụ trách:** Thái Nguyễn Tuấn Kiệt
- **Trạng thái:** Kế hoạch thiết kế *(điền tên hàm/node thực tế sau khi triển khai)*

## 1. Luồng xử lý (Input → Process → Output)

- **Input:** Tín hiệu ướt/khô từ **Cảm biến mưa** đưa vào ESP32.
- **Process:**
  - **ESP32 (`RainSensor` + `RoofController` + `ServoActuator`):** Xử lý cục bộ ngay trên mạch (vẫn chạy kể cả khi mất Wi-Fi):
    - Tín hiệu **ướt duy trì liên tục ≥ 0.5 giây** (`500ms`) → quay **Servo SG90** về góc đóng mái (`0°`).
    - Tín hiệu **khô duy trì liên tục ≥ 30 giây** (`30000ms`) → quay **Servo SG90** ra góc mở mái (`50°`).
  - `AgriGuardApp::updateRoof()` báo ngay mẫu đầu, lệnh đổi vị trí mái và trạng thái khi servo sẵn sàng trở lại. Nếu chỉ tín hiệu mưa thay đổi, `isWet` cần ổn định 250 ms trước khi cập nhật. Heartbeat 5 giây và gói đồng bộ khi kết nối lại dùng giá trị đã lọc. Bộ đếm 500 ms và 30000 ms của `RoofController` vẫn chạy từ lúc tín hiệu thô thay đổi.
- **Output:** Mái che đóng/mở tự động mượt trong giới hạn cơ khí `0–50°`; ô `roof-status` trên Dashboard hiển thị trạng thái và góc điều khiển nhận từ Node-RED.

## 2. Điểm cần mở khi Vấn đáp & Kiểm thử lỗi

1. File `firmware/src/sensors/RainSensor.cpp`, `controllers/RoofController.cpp` (bộ lọc thời gian 0.5s / 30s bằng `millis()`) và `actuators/ServoActuator.cpp` (giới hạn góc an toàn).
2. Node `mqtt in` (`agriguard/status/roof`) → `roof-status` trên Node-RED Editor.
3. **Tình huống thử lỗi:** Chạm nước thoáng qua dưới 0.5s (chống nhiễu) hoặc lau khô nhưng chưa đủ 30s → xác nhận servo không giật đóng/mở liên tục.
