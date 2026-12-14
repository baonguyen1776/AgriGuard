# Node-RED — Luồng xử lý và Giao diện Dashboard

## 1. Hiện trạng

`node-red/flows.json` là **bản tích hợp dùng để khởi động**. Từ thư mục gốc AgriGuard, chạy `npm --prefix node-red start` (hoặc `npm start` trong `node-red/`). Sau khi pull bản mới, dừng tiến trình cũ bằng Ctrl+C, chạy lại lệnh và tải lại Editor. Launcher không tự pull Git hay thay đổi flow đang chạy.

Mỗi lần khởi động, launcher kiểm tra file nguồn và đồng bộ sang `.runtime/flows.json`. Nếu bản runtime khác, launcher sao lưu bản đó vào `.runtime/flows.json.<mã>.bak` trước khi thay thế. Nếu nguồn bị thiếu hoặc không hợp lệ, launcher dừng thay vì chạy bản cũ. `npm run setup` chỉ chuẩn bị môi trường, không thay thế runtime đã có.

**Deploy trong Editor chỉ lưu vào runtime.** Trước khi khởi động lại, hãy xuất các thay đổi cần giữ. Trên máy tích hợp, dùng **Export → All flows → Formatted** để cập nhật `node-red/flows.json`. File trong `exports/` không được nạp tự động.

**Bản Bảo đang triển khai:** `exports/bao-flows.json` là export **Current flow / Formatted** của tab `[Bảo] AgriGuard`, đã nối CB1 + NC6. Subscribe `agriguard/telemetry/dht11`, nhận `{ tempC, humPct, seq }`; kiểm tra dữ liệu, hiển thị giờ nhận và quá hạn 10s. NC6 có danh sách tối đa 10 cảnh báo, hysteresis và cooldown 600000ms; đường gửi Pushsafer tự động đã nối. Node `CB1 - Chờ cảm biến` chỉ khởi tạo dòng trạng thái, không tạo số đo hoặc gọi API. Các node thử dư đã bỏ. Chỉ Import bản export riêng khi ghép tab trên máy tích hợp.

**Bằng chứng/giới hạn:** đã thử UI bằng mẫu an toàn và thấy cảnh báo quá hạn; đã gửi Pushsafer thành công lên iPhone đúng một lượt thử cuối. Chưa kiểm thử số đo từ ESP32 thật. Không bấm thử lại khi đường HTTP đang nối vì sẽ dùng quota. Cooldown dùng bộ nhớ context: mốc được giữ qua Deploy lại Function trong cùng tiến trình bằng `flow.nc6LastAlertAt`, nhưng không được bảo đảm sau khi khởi động lại Node-RED.

**NC9 trong cùng bản export:** Firebase Authentication REST và Firestore REST dùng `FIREBASE_WEB_API_KEY` / `FIREBASE_PROJECT_ID` từ môi trường; không dùng Service Account. Có lỗi hiển thị trong form, chuyển trang riêng từng socket, nút đăng xuất trên thanh tiêu đề và mã khôi phục ngẫu nhiên lưu bằng `sessionStorage`. Server lưu bản băm mã trong `flow.nc9SavedSessions`, giữ liên kết socket ở `flow.nc9Sessions`; F5 không gia hạn phiên. Phiên tối đa khoảng 59 phút 30 giây, không tự refresh token; context bộ nhớ mất khi Node-RED restart. Giữ Include Client Data và Accept Client Data cho `ui-template` / `ui-control` để không phát mã phiên cho các trình duyệt khác. Không Debug mật khẩu, token hoặc toàn bộ session context. Điều hướng về Sign In không ngăn dữ liệu Dashboard mặc định broadcast; kiểm tra quyền trước lệnh thiết bị và bảo vệ dữ liệu phía server còn chờ tích hợp. Chi tiết ở [NC9](../docs/features/NC9.md).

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
