# AgriGuard

Mô hình giám sát môi trường và mái che tự động: **ESP32 (C++ OOP) ↔ MQTT ↔ Node-RED (Xử lý + Dashboard)**. Đồ án nhóm của **Bảo** và **Kiệt**.

> **Hiện trạng CB1 + NC6 (`feat/bao`):** firmware đã có đọc DHT11, gửi JSON qua Wi-Fi/MQTT TLS và đã build/kiểm thử offline. Tab `[Bảo] AgriGuard` trong `node-red/exports/bao-flows.json` đã có hiển thị, báo quá hạn 10s, cảnh báo ngưỡng/cooldown 10 phút và Pushsafer; gửi thử thực tế đã được xác nhận trên iPhone. Chưa kiểm chứng bằng ESP32/DHT thật; phải điền Wi-Fi trong `firmware/include/Secrets.h` và xác nhận board/dây trước khi nạp. `node-red/flows.json` vẫn là wireframe gốc, không phải bản tích hợp mới. Các chức năng khác chưa được coi là hoàn thành.

> **NC9:** bản export hiện có đăng ký/đăng nhập Firebase REST, hồ sơ Firestore, phiên theo socket, khôi phục phiên trong cùng tab sau F5 và đăng xuất. Đây chưa phải lớp bảo vệ hoàn chỉnh cho dữ liệu Dashboard hay lệnh thiết bị; xem [trạng thái và giới hạn NC9](docs/features/NC9.md). NC5 vẫn chưa triển khai.

```text
AgriGuard/
├── firmware/                       # ESP32: C++/Arduino + PlatformIO (OOP phân tầng)
│   ├── include/                    # AppConfig.h + Secrets.example.h (tạo Secrets.h riêng ở máy)
│   ├── src/
│   │   ├── main.cpp                # Điểm vào mỏng gọi AgriGuardApp
│   │   ├── app/                    # Bộ điều phối trung tâm (AgriGuardApp)
│   │   ├── sensors/                # Lớp đọc cảm biến: DhtSensor (Bảo), RainSensor (Kiệt)
│   │   ├── actuators/              # Lớp phần cứng đầu ra: BuzzerActuator, ServoActuator (Kiệt)
│   │   ├── controllers/            # Logic nghiệp vụ: BuzzerController, RoofController (Kiệt)
│   │   └── comm/                   # Giao tiếp Wi-Fi & MQTT (MqttService)
│   └── lib/                        # Dành cho thư viện ngoài tải rời (nếu có)
├── node-red/
│   ├── flows.json                  # Bản tích hợp chính (hiện tại là wireframe mẫu)
│   ├── .env.example                # Danh sách tên biến môi trường (API key, Broker, Channel)
│   ├── exports/                    # Nơi Bảo & Kiệt xuất riêng Tab của mình khi làm online
│   └── README.md                   # Hướng dẫn tổ chức Tab, biến môi trường và bản đồ node
├── docs/
│   ├── setup-guide.md              # Quy trình làm việc nhóm online, ghép bài & bàn giao
│   ├── tech-stack.md               # Tổng hợp Tech Stack, lý do chọn, ưu nhược điểm & khắc phục
│   ├── feature-map.md              # Bản đồ chức năng, phân công & ánh xạ lớp OOP
│   ├── mqtt-contract.md            # Khung hợp đồng topic & JSON giữa ESP32 và Node-RED
│   ├── demo-guide.md               # Hướng dẫn chuẩn bị kịch bản vấn đáp
│   └── features/                   # Phiếu theo dõi từng chức năng (CB1..NC9)
└── AgriGuard.code-workspace        # Mở dự án trong VS Code
```

## Bắt đầu nhanh theo vai trò

- **Quy trình làm chung 2 máy:** đọc ngay [setup-guide.md](docs/setup-guide.md) để biết cách làm online không đụng file và cách gộp Tab Node-RED.
- **Kiến trúc & Công nghệ:** xem [tech-stack.md](docs/tech-stack.md) để nắm lý do chọn, ưu/nhược điểm và cách xử lý giới hạn của từng công nghệ (phục vụ báo cáo & vấn đáp).
- **Firmware ESP32:** xem [firmware/README.md](firmware/README.md).
- **Node-RED & Dashboard:** xem [node-red/README.md](node-red/README.md).
- **Phân công & Vấn đáp:** đối chiếu [feature-map.md](docs/feature-map.md) và [demo-guide.md](docs/demo-guide.md).
  - **Bảo:** `CB1` (DHT11), `NC5` (đọc lịch sử ThingSpeak), `NC6` (cảnh báo Pushsafer), `NC9` (Firebase Auth & Firestore).
  - **Kiệt:** `CB2` (còi MKE-M03), `NC1` (mưa + mái Servo SG90), `NC4` (ghi lịch sử ThingSpeak), `NC8` (chatbot Gemini).

## Nguyên tắc thiết kế

- **OOP/SOLID vừa đủ ở Firmware:** mỗi lớp một trách nhiệm rõ ràng (`sensors` đọc tín hiệu → `controllers` xử lý thời gian `millis()` → `actuators` xuất xung; `AgriGuardApp` hợp thành và điều phối qua `MqttService`). Không lạm dụng kế thừa phức tạp.
- **Node-RED tổ chức theo Tab & Flow:** tách Tab riêng cho Bảo và Kiệt khi phát triển, dùng `env.get(...)` đọc khóa từ môi trường, tuyệt đối không lưu mật khẩu/token vào Git.
- Chức năng thông báo nhanh `NC6` chuyển từ IFTTT Webhooks (thu phí) sang **Pushsafer**; lưu ý ghi chú rõ thay đổi dịch vụ này trong báo cáo/xác nhận với giảng viên.
