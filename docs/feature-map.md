# Bản đồ chức năng và ánh xạ OOP (Kế hoạch)

## 1. Phân công xuyên suốt (End-to-End)

Mỗi thành viên chịu trách nhiệm trọn vẹn luồng dữ liệu của chức năng mình đảm nhận (**Thiết bị ↔ Firmware OOP ↔ MQTT ↔ Tab Node-RED ↔ Giao diện / Dịch vụ Cloud**):

| ID | Phụ trách | Luồng dữ liệu chính | Lớp C++ (`firmware/src/`) | Node-RED & Dịch vụ |
| --- | --- | --- | --- | --- |
| [CB1](features/CB1.md) | **Bảo** | DHT11 (2s) → ESP32 → MQTT → Node-RED → Dashboard (cảnh báo quá 10s) | `sensors/DhtSensor` | Tab Bảo (`CB1`), ô nhiệt/ẩm |
| [CB2](features/CB2.md) | **Kiệt** | Dashboard → Node-RED → MQTT → ESP32 → Còi (tối đa 3s) & xác nhận lại | `actuators/BuzzerActuator`, `controllers/BuzzerController` | Tab Kiệt (`CB2`), `alert-btn` |
| [NC1](features/NC1.md) | **Kiệt** | Mưa (ướt ≥ 0.5s đóng, khô ≥ 30s mở) → Servo SG90 (0–50°); báo góc lên web | `sensors/RainSensor`, `actuators/ServoActuator`, `controllers/RoofController` | Tab Kiệt (`NC1`), `roof-status` |
| [NC4](features/NC4.md) | **Kiệt** | Số đo & sự kiện từ MQTT → Node-RED xếp hàng/tách luồng → ghi ThingSpeak | *(Dùng dữ liệu từ CB1, CB2, NC1)* | Tab Kiệt (`NC4`), ThingSpeak Write |
| [NC5](features/NC5.md) | **Bảo** | Chọn 1h/24h trên web → Node-RED đọc ThingSpeak → vẽ biểu đồ lịch sử | *(Không đụng firmware)* | Tab Bảo (`NC5`), ThingSpeak Read |
| [NC6](features/NC6.md) | **Bảo** | Số đo DHT11 qua MQTT → Node-RED so ngưỡng → Pushsafer → điện thoại | *(Nhận từ luồng CB1)* | Tab Bảo (`NC6`), Pushsafer API |
| [NC8](features/NC8.md) | **Kiệt** | Câu hỏi user → Node-RED lấy số đo + lịch sử gửi Gemini → hiển thị câu trả lời | *(Không điều khiển thiết bị)* | Tab Kiệt (`NC8`), Gemini API |
| [NC9](features/NC9.md) | **Bảo** | Đăng ký/đăng nhập → Firebase Auth → kiểm tra quyền thiết bị trên Firestore | *(Không đụng firmware)* | Tab Bảo (`NC9`), Firebase Auth/Firestore |

## 2. Ánh xạ kiến trúc 4 tầng OOP trong `firmware/`

| Tầng | Lớp / File | Trách nhiệm duy nhất (SRP) | Phụ trách |
| --- | --- | --- | --- |
| **Cấu hình** | `include/AppConfig.h`, `include/Secrets.example.h` | Hằng số chung không bí mật; mẫu biến mật cục bộ | Dùng chung |
| **Input (`sensors/`)** | `DhtSensor`, `RainSensor` | Đọc tín hiệu vật lý từ cảm biến và kiểm tra tính hợp lệ | Bảo (`DhtSensor`), Kiệt (`RainSensor`) |
| **Output (`actuators/`)** | `BuzzerActuator`, `ServoActuator` | Đóng/ngắt chân GPIO và xuất góc PWM an toàn | Kiệt |
| **Nghiệp vụ (`controllers/`)** | `BuzzerController`, `RoofController` | Đếm thời gian `millis()` không chặn luồng, ra quyết định điều khiển | Kiệt |
| **Giao tiếp (`comm/`)** | `MqttService` | Quản lý kết nối Wi-Fi/MQTT, publish/subscribe chuỗi JSON | Dùng chung |
| **Điều phối (`app/`)** | `AgriGuardApp` | Hợp thành (Composition) các đối tượng con và điều phối vòng lặp | Dùng chung |

## 3. Cách lần dấu khi giảng viên hỏi vấn đáp

Đi dọc từ mã chức năng (`CB1`..`NC9`) qua từng chặng:
1. Mở phiếu tương ứng trong `docs/features/` để nắm Input → Process → Output và trường hợp lỗi.
2. Nếu có phần cứng: mở lớp tương ứng trong `firmware/src/` trên VS Code.
3. Mở **Node-RED Editor** trên trình duyệt, vào đúng Tab của người phụ trách, mở `MQTT node` → `Function node` → `Debug` → `UI node`.
4. Nếu có dịch vụ ngoài: mở trang ThingSpeak / Pushsafer / Firebase đối chiếu dữ liệu thực tế (che khóa bí mật).
