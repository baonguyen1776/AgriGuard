# NC6 — Cảnh báo nhanh về điện thoại khi vượt ngưỡng (Pushsafer)

- **Người phụ trách:** Nguyễn Phương Gia Bảo
- **Trạng thái:** Đã triển khai và kiểm thử phần mềm trên tab `[Bảo] AgriGuard`; gửi thử Pushsafer thành công, iPhone đã nhận. Chưa xác nhận luồng đọc cảm biến vật lý. Chuyển từ IFTTT Webhooks trong Proposal sang **Pushsafer** theo quyết định đã chốt; phải ghi rõ thay đổi này trong báo cáo/xác nhận với giảng viên, không coi là giữ nguyên dịch vụ trong Proposal.

## 1. Luồng xử lý (Input → Process → Output)

- **Input:** Dữ liệu nhiệt độ và độ ẩm từ DHT11 gửi qua ESP32 → MQTT (`agriguard/telemetry/dht11`).
- **Process:**
  - **Node-RED (Tab `[Bảo] AgriGuard`):** `CB1 - Kiểm tra DHT` bỏ bản tin retained, kiểm tra số đo rồi nối vào `NC6 - Kiểm tra ngưỡng và Cooldown`. Ngưỡng cảnh báo: nhiệt độ `<15` hoặc `>35` °C, độ ẩm `<40` hoặc `>85` %. Hysteresis chỉ tắt trạng thái khi nhiệt độ về `16..34` °C và độ ẩm `42..83` %. Giữ tối đa 10 thông báo mới nhất trong `flow.notifications`.
  - **Chống lặp:** `context.lastAlertAt` và mốc dự phòng `flow.nc6LastAlertAt` chặn cảnh báo tiếp trong `600000ms`, kể cả an toàn rồi vượt ngưỡng lại. Mốc dự phòng giữ qua Deploy lại Function trong cùng tiến trình; context hiện là bộ nhớ, không bảo đảm cooldown qua lần khởi động lại Node-RED. Khi trạng thái cảnh báo vẫn bật, chỉ được gửi tiếp sau khi hết cooldown.
  - Khi phát hiện vượt ngưỡng mới, lấy `env.get("PUSHSAFER_PRIVATE_KEY")` và `env.get("PUSHSAFER_DEVICE_ID")` gọi API **Pushsafer** (`https://www.pushsafer.com/api`), đồng thời cập nhật danh sách thông báo trên Dashboard (`wireframe-notifications`).
- **Output:** Thông báo đẩy (Push Notification) từ ứng dụng **Pushsafer** hiện trên điện thoại kèm số đo vượt ngưỡng và thời điểm xảy ra.

## Trạng thái bàn giao và giới hạn

- Cổng 1 của Function NC6 -> `wireframe-notifications`; Vue lặp mảng và hiển thị lời nhắc khi chưa có cảnh báo.
- Cổng 2 -> `NC6 - Setup Pushsafer` -> `NC6 - Gửi Pushsafer` -> `NC6 - Phản hồi Pushsafer`. Đường HTTP trong bản export **đang nối để chạy tự động**, không còn chế độ test chỉ Debug.
- Chỉ Debug payload phản hồi sau HTTP, không Debug toàn bộ msg hoặc payload chứa khóa trước HTTP. Thiếu cấu hình thì dừng; không có cơ chế tự retry tiêu hao quota khi API lỗi.
- Đã kiểm thử offline bốn ngưỡng, mốc 600000ms, hysteresis, hồi phục, Deploy lại context và giới hạn danh sách. Thử UI bằng dữ liệu an toàn; quá 10s có cảnh báo dữ liệu cũ. Một lượt gửi thật trước đó trả `status: 1`, `message transmitted` và iPhone đã nhận; không gửi thêm khi bàn giao.
- Bản export được lưu từ Editor vào `node-red/exports/bao-flows.json`, chỉ tab Bảo và các config phụ thuộc; không chỉnh tay `node-red/flows.json`.
- Phần cứng còn phải xác nhận: Wi-Fi trong `Secrets.h`, CA/ACL broker với thiết bị, đúng board và dây DHT11; xem `firmware/README.md`. Không tuyên bố các kiểm thử này đã chạy.

## 2. Điểm cần mở khi Vấn đáp & Kiểm thử lỗi

1. Node `function` kiểm tra ngưỡng & chống lặp (cooldown) + node gọi API Pushsafer (`http request` hoặc `pushsafer`) trên Node-RED Editor.
2. Trang Dashboard quản lý thiết bị/lịch sử tin nhắn trên Pushsafer và thông báo thực tế nhận được trên điện thoại *(nhớ che Private Key)*.
3. **Tình huống thử lỗi:** Giữ nhiệt độ cao liên tục trong 20 giây (10 chu kỳ đọc DHT11) → xác nhận chỉ bắn 1 thông báo đầu tiên trong chu kỳ cooldown, không dội 10 thông báo liên tiếp làm hết quota miễn phí.
