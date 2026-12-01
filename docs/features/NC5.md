# NC5 — Truy vấn và vẽ biểu đồ lịch sử từ ThingSpeak

- **Người phụ trách:** Nguyễn Phương Gia Bảo
- **Trạng thái:** Kế hoạch thiết kế *(điền tên node/field thực tế sau khi triển khai)*

## 1. Luồng xử lý (Input → Process → Output)

- **Input:** Người dùng chọn khoảng thời gian **1 giờ qua** hoặc **24 giờ qua** (`duration-toggle`) trên Dashboard.
- **Process:**
  - **Node-RED (Tab `[Bảo] NC5`):** Lấy `THINGSPEAK_CHANNEL_ID` và `THINGSPEAK_READ_API_KEY` từ biến môi trường, gọi REST API ThingSpeak lấy tập điểm dữ liệu tương ứng khoảng 1h/24h.
  - Chuyển đổi mảng `feeds` từ ThingSpeak sang định dạng chuỗi thời gian của `@flowfuse/node-red-dashboard` (`ui-chart`) và thay thế luồng dữ liệu giả `sample-data`.
- **Output:** Biểu đồ lịch sử nhiệt độ (`temp-history-chart`) và độ ẩm (`hum-history-chart`) cập nhật đúng khung giờ; hiển thị thông báo rõ ràng trên UI nếu kênh rỗng hoặc lỗi mạng.

## 2. Điểm cần mở khi Vấn đáp & Kiểm thử lỗi

1. Tab `[Bảo] NC5` trên Node-RED Editor: `duration-toggle` → `function` tạo tham số truy vấn → `http request` → `function` chuẩn hóa dữ liệu biểu đồ → `ui-chart`.
2. Đối chiếu điểm đầu/cuối trên biểu đồ Dashboard với bảng dữ liệu gốc trên ThingSpeak.
3. **Tình huống thử lỗi:** Sai Read API Key hoặc mất kết nối tới ThingSpeak → xác nhận Dashboard hiện thông báo lỗi thay vì treo biểu đồ cũ không rõ nguyên nhân.
