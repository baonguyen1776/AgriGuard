# Node-RED — Luồng xử lý và Giao diện Dashboard

## 1. Hiện trạng

`flows.json` hiện là **bản snapshot xuất từ wireframe mẫu**, gồm giao diện Dashboard (`/dashboard`), trang Sign Up, Sign In và các ô hiển thị giả lập. Các biểu đồ, nút bấm và khung đăng nhập hiện chưa nối MQTT hay dịch vụ thật.

- **Node-RED Editor (`http://127.0.0.1:1880`):** nơi kéo nối node, viết JavaScript trong `Function node`, theo dõi `Debug` và bấm **Deploy** *(đây cũng là màn hình mở ra chỉ bài khi vấn đáp)*.
- **Dashboard (`http://127.0.0.1:1880/dashboard`):** giao diện người dùng chạy trực tiếp từ gói `@flowfuse/node-red-dashboard` (`1.36.0`), không tách project frontend riêng.

## 2. Cấu trúc thư mục chống xung đột khi làm nhóm

```text
node-red/
├── flows.json            # Bản TÍCH HỢP CHÍNH (All flows) - chỉ cập nhật từ máy tích hợp
├── .env.example          # Mẫu tên biến môi trường (copy thành .env cục bộ, không commit .env)
└── exports/              # Nơi xuất Tab riêng khi làm online:
    ├── README.md         # Quy ước xuất/nhập từng Tab
    ├── bao-flows.json    # (Tạo khi làm) Chỉ xuất các Tab của Bảo: CB1, NC5, NC6, NC9
    └── kiet-flows.json   # (Tạo khi làm) Chỉ xuất các Tab của Kiệt: CB2, NC1, NC4, NC8
```

## 3. Bản đồ node giao diện hiện có ↔ chức năng cần nối

| ID | Người | Node giao diện sẵn trong wireframe | Việc cần triển khai trên Tab riêng |
| --- | --- | --- | --- |
| `CB1` | Bảo | `temperature-value`, `humidnity-value` *(tên gốc)* | Nhận MQTT mỗi 2s, kiểm tra dữ liệu cũ quá 10s và cập nhật UI |
| `CB2` | Kiệt | `alert-btn` | Gửi lệnh bật/tắt còi kèm hạn lệnh qua MQTT, cập nhật UI khi nhận xác nhận từ ESP32 |
| `NC1` | Kiệt | `roof-status` | Nhận trạng thái và góc mái đã ra lệnh từ ESP32 qua MQTT |
| `NC4` | Kiệt | *(Chưa có node)* | Tách số đo & sự kiện từ MQTT, xếp hàng khi rớt mạng và ghi lên ThingSpeak |
| `NC5` | Bảo | `duration-toggle` → `sample-data` → `temp-history-chart`, `hum-history-chart` | Thay `sample-data` bằng truy vấn lịch sử 1h/24h từ ThingSpeak và báo lỗi nếu có |
| `NC6` | Bảo | `wireframe-notifications` | So ngưỡng nhiệt/ẩm từ MQTT, gửi cảnh báo qua Pushsafer và ghi nhận thông báo |
| `NC8` | Kiệt | `message-input`, `send-btn`, `wireframe-message-container` | Đính kèm số đo hiện tại/lịch sử vào câu hỏi gửi Gemini API, trả lời kèm mốc thời gian |
| `NC9` | Bảo | `signup-form`, `signin-form`, `signup-form-centered`, `signin-form-centered` | Kết nối Firebase Auth xác thực, kiểm tra quyền thiết bị trên Firestore *(rà lại cú pháp CSS comment trong 2 template)* |

## 4. Quy tắc làm việc & bảo mật trên Node-RED

1. **Chia Tab rõ ràng:** đặt tên Tab theo người phụ trách (ví dụ `[Bảo] CB1 & NC6`, `[Kiệt] CB2 & NC1`) để khi Export `Current flow` ra `exports/` không lôi theo Tab của đồng đội.
2. **Đọc khóa qua biến môi trường:** dùng `env.get("GEMINI_API_KEY")`, `env.get("THINGSPEAK_WRITE_API_KEY")`... theo danh sách trong [.env.example](.env.example). Tuyệt đối không dán cứng secret vào `Function node` hay URL của `http request node`.
3. **Không sửa tay `flows.json`:** mọi chỉnh sửa thực hiện trên Node-RED Editor rồi xuất theo quy trình tại [setup-guide.md](../docs/setup-guide.md).
