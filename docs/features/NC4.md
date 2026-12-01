# NC4 — Lưu lịch sử số đo và sự kiện lên ThingSpeak

- **Người phụ trách:** Thái Nguyễn Tuấn Kiệt
- **Trạng thái:** Kế hoạch thiết kế *(điền tên node/field thực tế sau khi triển khai)*

## 1. Luồng xử lý (Input → Process → Output)

- **Input:** Số đo nhiệt/ẩm (`agriguard/telemetry/dht11`) và sự kiện trạng thái mưa/mái/còi (`agriguard/status/...`) từ ESP32 qua MQTT.
- **Process:**
  - **Node-RED (Tab `[Kiệt] NC4`):** Gắn thời gian chuẩn, tách dữ liệu đo định kỳ và sự kiện trạng thái, điều tiết tốc độ gửi theo giới hạn chu kỳ miễn phí của ThingSpeak (~15s/lần) và xếp hàng tạm trong bộ nhớ khi mất kết nối mạng.
  - Đọc khóa `env.get("THINGSPEAK_WRITE_API_KEY")` gửi HTTP tới ThingSpeak.
- **Output:** Các bản ghi theo thời gian xuất hiện trên kênh ThingSpeak (phục vụ luôn cho `NC5`).

## 2. Điểm cần mở khi Vấn đáp & Kiểm thử lỗi

1. Tab `[Kiệt] NC4` trên Node-RED Editor: node nhận MQTT, `function` tách field / hàng đợi và `http request` gọi API ThingSpeak.
2. Trang quản trị Channel trên ThingSpeak đối chiếu các cột `field1..fieldN` và mốc thời gian *(che Write API Key)*.
3. **Tình huống thử lỗi:** Gửi dồn dập dưới 15 giây hoặc giả lập lỗi mạng HTTP → xác nhận hàng đợi không làm mất bản tin quan trọng và không bị ThingSpeak từ chối (`0`).
