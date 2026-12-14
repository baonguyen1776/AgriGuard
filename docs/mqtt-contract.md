# Hợp đồng giao tiếp MQTT

**CB1/NC6:** thống nhất topic tích hợp `agriguard/telemetry/dht11` và payload `tempC`, `humPct`, `seq` giữa firmware (`include/AppConfig.h`) và tab `[Bảo] AgriGuard`. Các hợp đồng CB2/NC1 bên dưới vẫn cần Kiệt xác nhận khi tích hợp; tài liệu này không tuyên bố các nhánh đó đã hoàn thiện.

## 1. Quy ước kết nối & Client ID

- **Broker dự kiến:** **EMQX Cloud Serverless** (cổng `8883` TLS, đặt `Spend Limit = 0`; ghi `Host` thật đuôi `.emqxsl.com` vào đây sau khi tạo, còn mật khẩu lưu riêng trong `Secrets.h` và `.env`).
- **Client ID bắt buộc khác nhau:**
  - ESP32 thật: `agriguard-esp32-main`
  - Node-RED máy Bảo: `agriguard-nodered-bao`
  - Node-RED máy Kiệt: `agriguard-nodered-kiet`

## 2. Bảng Topic & Cấu trúc JSON

| Topic | Chiều truyền | Chức năng liên quan | Mẫu Payload JSON dự kiến | Ghi chú nghiệp vụ |
| --- | --- | --- | --- | --- |
| `agriguard/telemetry/dht11` | ESP32 → Node-RED | `CB1`, `NC4`, `NC6`, `NC8` | `{"tempC": 30.5, "humPct": 72.0, "seq": 12}` | Gửi mỗi 2s; Node-RED gắn mốc thời gian nhận và báo cũ nếu quá 10s không có gói mới |
| `agriguard/cmd/buzzer` | Node-RED → ESP32 | `CB2` | `{"action": "ON", "issuedAtMs": 1700000000000, "ttlMs": 5000}` | Kèm thời điểm phát lệnh để ESP32 từ chối lệnh cũ bị kẹt mạng (không dùng `retain = true` cho lệnh!) |
| `agriguard/status/buzzer` | ESP32 → Node-RED | `CB2`, `NC4` | `{"ringing": true, "reason": "CMD_ACCEPTED"}` | Dashboard chỉ cập nhật trạng thái còi từ dữ liệu ESP32 gửi về. ESP32 báo trạng thái khi xử lý lệnh, khi còi tự tắt sau 3 giây và định kỳ mỗi 2 giây (`STATE_SYNC`). Gói định kỳ chỉ cập nhật còi đang bật hay tắt, không xác nhận đã xử lý lần bấm nút vừa rồi. Không bật retain cho topic này. |
| `agriguard/status/roof` | ESP32 → Node-RED | `NC1`, `NC4`, `NC8` | `{"state": "CLOSED", "commandedAngleDeg": 0, "isWet": true}` | Phản ánh góc đã ra lệnh tại ESP32 khi mưa ≥ 0.5s hoặc khô ≥ 30s |

> **Lưu ý:** Khi đang thử nghiệm riêng ở nhà bằng node `Inject`, có thể thêm tiền tố `dev-bao/` hoặc `dev-kiet/` vào trước topic để không làm nhiễu máy của đồng đội.

## 3. Quy tắc CB1/NC6 đang áp dụng

- DHT11 được đọc mỗi 2 giây; chỉ gửi số đo hợp lệ, không gửi lại số đo cũ thay cho lỗi đọc mới.
- Firmware xuất `tempC`/`humPct` dạng số hữu hạn và `seq` dạng số nguyên. Node-RED gắn `msg.receivedAt` theo thời điểm nhận, không dùng `millis()` trên ESP32 làm thời gian lịch.
- Telemetry không `retain`; ngắt nguồn hoặc rút DHT phải dẫn tới báo quá hạn **sau 10 giây** kể từ bản tin hợp lệ cuối.
- MQTT TLS cần kiểm tra CA và đồng hồ hệ thống đúng. Không dùng `setInsecure()` để bỏ kiểm tra chứng chỉ.
- NC6 dùng ngưỡng mặc định `<15°C`, `>35°C`, `<40%`, `>85%`, có hysteresis và cooldown 10 phút. Mốc `lastAlertAt` trong node context có dự phòng `flow.nc6LastAlertAt`, giúp giữ khóa khi Function được deploy lại trong cùng tiến trình. Context bộ nhớ vẫn mất khi Node-RED khởi động lại; không coi đây là bảo đảm quota qua mọi lần restart. Không nối luồng mô phỏng vào đường Pushsafer thật nếu chưa chủ động cho phép tiêu hao quota.
