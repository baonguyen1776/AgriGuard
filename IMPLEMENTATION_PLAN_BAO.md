# Roadmap gọn cho Bảo (`CB1`, `NC6`, `NC5`, `NC9`) — Không rườm rà

## Quy tắc cứng (Đọc kỹ nếu dùng AI hỗ trợ)
- **KHÔNG** tạo thêm nhánh con (`foundation`, `simulator`...), làm duy nhất trên nhánh **`feat/bao`**.
- **KHÔNG** tạo thêm file test giả, script phụ, hay Tab Simulator thừa thãi.
- **KHÔNG** sửa file C++ của Kiệt (`RainSensor`, `Buzzer*`, `Roof*`) và **KHÔNG** commit đè `node-red/flows.json` khi chưa ghép bài cuối. **Ghi chú lịch sử trước tích hợp:** CB1 từng dùng `kDhtPin = 14`; các chân của Kiệt khi đó còn `-1`. **Bản ghép cuối:** người dùng đã chọn mapping `main`/Kiệt: DHT11 GPIO17, còi GPIO25, servo 1 GPIO26, servo 2 GPIO14, mưa DO GPIO27. Không dùng lại mapping cũ hoặc đấu DHT11 trùng servo 2 ở GPIO14; vẫn phải kiểm tra dây/nguồn thực tế trước khi nạp.
- Mọi secret đọc từ `node-red/.env` (qua `${TEN_BIEN}` hoặc `env.get("TEN_BIEN")`). Pushsafer chỉ còn ~47 lượt free nên **cấm gọi lặp không có cooldown**.

---

## Giải quyết vụ "Khác Tab nối giao diện & ghép với Kiệt kiểu gì?"

Trong `@flowfuse/node-red-dashboard`, vị trí hiển thị trên trang `/dashboard` nằm ở thuộc tính **`Group`** của từng node, **không phụ thuộc nó nằm ở Tab kéo thả nào**!
- Tạo **ĐÚNG 1 Tab duy nhất** tên **`[Bảo] AgriGuard`**.
- Qua tab `Wireframe AgriGuard`, quét chọn các cục UI thuộc phần của Bảo (`temperature-value`, `humidnity-value`, `duration-toggle`, `temp-history-chart`, `hum-history-chart`, `wireframe-notifications`, `signup-form`, `signin-form` + 2 template CSS đăng nhập, bỏ cục `sample-data` đi) $\rightarrow$ bấm **`Ctrl + X` (Cut)** $\rightarrow$ sang Tab **`[Bảo] AgriGuard`** bấm **`Ctrl + V` (Paste)**.
- Trang `/dashboard` vẫn giữ nguyên giao diện 100%, mà toàn bộ `MQTT -> Function -> UI` của Bảo nối dây trực tiếp trên **1 màn hình duy nhất**!
- **Lúc ghép bài với Kiệt:** Mở máy tích hợp, xoá mấy cục UI cũ của Bảo ở `Wireframe AgriGuard` đi rồi `Import` file `node-red/exports/bao-flows.json` vào là chạy ăn khớp ngay, không phải nối lại dây.

---

## Thứ tự làm thẳng 4 chức năng (4 bước cuốn chiếu)

> Cập nhật bàn giao CB1/NC6: dùng topic chạy thật `agriguard/telemetry/dht11` khớp firmware; các topic `bao/dht11`/`dev-bao/...` bên dưới chỉ là lịch sử thử riêng. CB1 + NC6 đã build/test phần mềm và gửi Pushsafer thử thành công, chưa xác nhận phần cứng. Trước khi nạp, điền Wi-Fi cục bộ và đối chiếu `firmware/README.md`. Thứ tự tiếp theo theo Bảo chốt là **NC9 rồi NC5**; chưa triển khai hai chức năng này trong đợt bàn giao CB1/NC6.

> Tiến độ sau đợt bàn giao trên: NC9 đã có luồng tài khoản Firebase REST, hồ sơ Firestore, khôi phục phiên sau F5 trong cùng tab và đăng xuất trong bản export. Chưa hoàn tất quyền lệnh thiết bị/bảo vệ dữ liệu Dashboard; xem `docs/features/NC9.md`. Công việc tiếp theo là NC5, không mở rộng thêm chức năng ngoài phạm vi đã chốt.

### Bước 1: `CB1` — Đọc nhiệt/ẩm DHT11 & Báo quá hạn 10s (~2h)
1. **Node-RED (Tab `[Bảo] AgriGuard`):**
   - Tạo 1 cục `mqtt in` (Server: `${MQTT_BROKER_HOST}`, Port `8883` bật TLS, Client ID `${MQTT_CLIENT_ID}`, User `${MQTT_USERNAME}`, Pass `${MQTT_PASSWORD}`, Topic: `dev-bao/agriguard/telemetry/dht11`, Output: `parsed JSON`). *(Đặt 1 cục `inject` + `mqtt out` nhỏ ngay góc trên cùng Tab này để bấm bắn JSON mẫu `{"tempC":30.5,"humPct":72.0,"seq":1}` lúc test).*
   - Nối `mqtt in` vào `Function`: kiểm tra `tempC`, `humPct` là số hợp lệ $\rightarrow$ xuất ra `temperature-value` và `humidnity-value` kèm giờ cập nhật.
   - Gắn thêm 1 cục `trigger` (chờ `10s`, tích *extend delay if new message arrives*): nếu quá 10s không có gói mới thì bắn chữ cảnh báo `"Dữ liệu cũ (>10s)"` ra giao diện.
2. **Firmware C++ (`firmware/src/sensors/DhtSensor.h/.cpp`):**
   - Viết gọn hàm đọc theo chu kỳ `2000ms` và kiểm tra hợp lệ (`!isnan(...)`), chạy `pio run -d firmware` đảm bảo build xanh.

### Bước 2: `NC6` — Cảnh báo vượt ngưỡng qua Pushsafer (~1.5h)
- Vẫn từ đầu ra cục `mqtt in` ở Bước 1, nối rẽ nhánh sang 1 cục `Function` kiểm tra ngưỡng (ví dụ `tempC > 35` hoặc `humPct < 40`).
- Lưu biến trạng thái `context.get('lastAlertAt')` khóa **cooldown 10 phút** (tránh tốn lượt free).
- Khi vượt ngưỡng mới: vừa cập nhật danh sách `wireframe-notifications` trên Web, vừa gửi `http request` `POST https://www.pushsafer.com/api` (lấy `env.get("PUSHSAFER_PRIVATE_KEY")` và `env.get("PUSHSAFER_DEVICE_ID")`). Chỉ bấm test thật **1 lần** xác nhận thông báo nổ trên iPhone (`111106`).

### Bước 3: `NC5` — Biểu đồ lịch sử 1h / 24h từ ThingSpeak (~2h)
- Từ cục `duration-toggle` (`1 giờ qua` / `24 giờ qua`) nối sang `Function` tạo URL gọi `GET https://api.thingspeak.com/channels/${THINGSPEAK_CHANNEL_ID}/feeds.json` kèm `api_key` (`THINGSPEAK_READ_API_KEY`) và khoảng thời gian tương ứng.
- Qua `http request` $\rightarrow$ `Function` tách `field1` (Nhiệt độ) đẩy vào `temp-history-chart`, `field2` (Độ ẩm) đẩy vào `hum-history-chart` (nếu mảng rỗng hoặc lỗi mạng thì báo lỗi rõ lên UI).

### Bước 4: `NC9` — Đăng ký / Đăng nhập Firebase Auth & Firestore (~3h — Làm cuối cùng)
- Nối `signup-form` và `signin-form` gọi REST API Firebase Auth (`identitytoolkit.googleapis.com` với `FIREBASE_WEB_API_KEY`).
- Nhận `idToken` + `localId` $\rightarrow$ gọi REST API Firestore (`agriguard-dc1db`) lưu/đọc document `users/{uid}` $\rightarrow$ lưu phiên theo `msg._client.socketId` và chuyển sang trang Dashboard chính.

---

## Đóng gói sau mỗi bước
Trên Tab `[Bảo] AgriGuard` bấm Menu `☰ -> Export -> Current flow` lưu vào `node-red/exports/bao-flows.json` $\rightarrow$ `git commit` và `git push origin feat/bao`.
