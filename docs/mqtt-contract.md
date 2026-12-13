# Hợp đồng giao tiếp MQTT (Bản dự thảo chờ nhóm chốt)

Trước khi bắt tay viết code cho từng nhánh, **Bảo và Kiệt** rà soát và chốt chính thức các thông số dưới đây để cả Firmware C++ (`include/AppConfig.h`) lẫn các Tab Node-RED khớp nhau 100%.

## 1. Quy ước kết nối & Client ID

- **Broker dự kiến:** **EMQX Cloud Serverless** (cổng `8883` TLS, đặt `Spend Limit = 0`; ghi `Host` thật đuôi `.emqxsl.com` vào đây sau khi tạo, còn mật khẩu lưu riêng trong `Secrets.h` và `.env`).
- **Client ID bắt buộc khác nhau:**
  - ESP32 thật: `agriguard-esp32-main`
  - Node-RED máy Bảo: `agriguard-nodered-bao`
  - Node-RED máy Kiệt: `agriguard-nodered-kiet`

## 2. Bảng Topic & Cấu trúc JSON dự kiến

| Topic | Chiều truyền | Chức năng liên quan | Mẫu Payload JSON dự kiến | Ghi chú nghiệp vụ |
| --- | --- | --- | --- | --- |
| `agriguard/telemetry/dht11` | ESP32 → Node-RED | `CB1`, `NC4`, `NC6`, `NC8` | `{"tempC": 30.5, "humPct": 72.0, "seq": 12}` | Gửi mỗi 2s; Node-RED gắn mốc thời gian nhận và báo cũ nếu quá 10s không có gói mới |
| `agriguard/cmd/buzzer` | Node-RED → ESP32 | `CB2` | `{"action": "ON", "issuedAtMs": 1700000000000, "ttlMs": 5000}` | Kèm thời điểm phát lệnh để ESP32 từ chối lệnh cũ bị kẹt mạng (không dùng `retain = true` cho lệnh!) |
| `agriguard/status/buzzer` | ESP32 → Node-RED | `CB2`, `NC4` | `{"ringing": true, "reason": "CMD_ACCEPTED"}` | Dashboard chỉ cập nhật trạng thái còi từ dữ liệu ESP32 gửi về. ESP32 báo trạng thái khi xử lý lệnh, khi còi tự tắt sau 3 giây và định kỳ mỗi 2 giây (`STATE_SYNC`). Gói định kỳ chỉ cập nhật còi đang bật hay tắt, không xác nhận đã xử lý lần bấm nút vừa rồi. Không bật retain cho topic này. |
| `agriguard/status/roof` | ESP32 → Node-RED | `NC1`, `NC4`, `NC8` | `{"state": "CLOSED", "commandedAngleDeg": 0, "isWet": true}` | Phản ánh góc đã ra lệnh tại ESP32 khi mưa ≥ 0.5s hoặc khô ≥ 30s |

> **Lưu ý:** Khi đang thử nghiệm riêng ở nhà bằng node `Inject`, có thể thêm tiền tố `dev-bao/` hoặc `dev-kiet/` vào trước topic để không làm nhiễu máy của đồng đội.