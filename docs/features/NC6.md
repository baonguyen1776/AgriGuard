# NC6 — Cảnh báo nhanh về điện thoại khi vượt ngưỡng (Pushsafer)

- **Người phụ trách:** Nguyễn Phương Gia Bảo
- **Trạng thái:** Kế hoạch thiết kế *(chuyển từ IFTTT Webhooks trong Proposal sang **Pushsafer** do IFTTT Webhooks thu phí; lưu ý ghi rõ lý do đổi trong báo cáo cuối kỳ / báo giảng viên)*

## 1. Luồng xử lý (Input → Process → Output)

- **Input:** Dữ liệu nhiệt độ và độ ẩm từ DHT11 gửi qua ESP32 → MQTT (`agriguard/telemetry/dht11`).
- **Process:**
  - **Node-RED (Tab `[Bảo] CB1 & NC6`):** So sánh giá trị đo với ngưỡng an toàn đã cấu hình, bắt buộc có cơ chế chống bắn lặp liên tục (*cooldown / hysteresis*) để không spam điện thoại và không làm cạn lượt gọi miễn phí của tài khoản Pushsafer.
  - Khi phát hiện vượt ngưỡng mới, lấy `env.get("PUSHSAFER_PRIVATE_KEY")` và `env.get("PUSHSAFER_DEVICE_ID")` gọi API **Pushsafer** (`https://www.pushsafer.com/api`), đồng thời cập nhật danh sách thông báo trên Dashboard (`wireframe-notifications`).
- **Output:** Thông báo đẩy (Push Notification) từ ứng dụng **Pushsafer** hiện trên điện thoại kèm số đo vượt ngưỡng và thời điểm xảy ra.

## 2. Điểm cần mở khi Vấn đáp & Kiểm thử lỗi

1. Node `function` kiểm tra ngưỡng & chống lặp (cooldown) + node gọi API Pushsafer (`http request` hoặc `pushsafer`) trên Node-RED Editor.
2. Trang Dashboard quản lý thiết bị/lịch sử tin nhắn trên Pushsafer và thông báo thực tế nhận được trên điện thoại *(nhớ che Private Key)*.
3. **Tình huống thử lỗi:** Giữ nhiệt độ cao liên tục trong 20 giây (10 chu kỳ đọc DHT11) → xác nhận chỉ bắn 1 thông báo đầu tiên trong chu kỳ cooldown, không dội 10 thông báo liên tiếp làm hết quota miễn phí.
