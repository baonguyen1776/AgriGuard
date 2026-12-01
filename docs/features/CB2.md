# CB2 — Điều khiển còi cảnh báo từ Web (Buzzer)

- **Người phụ trách:** Thái Nguyễn Tuấn Kiệt
- **Trạng thái:** Kế hoạch thiết kế *(điền tên hàm/node thực tế sau khi triển khai)*

## 1. Luồng xử lý (Input → Process → Output)

- **Input:** Người dùng bấm nút bật/dừng còi (`alert-btn`) trên Dashboard.
- **Process:**
  - **Node-RED (Tab `[Kiệt] CB2 & NC1`):** Đóng gói lệnh kèm thời điểm phát lệnh (`issuedAtMs`, `ttlMs`) gửi lên topic `agriguard/cmd/buzzer` (không bật `retain`). Chưa vội đổi trạng thái thành công trên UI cho tới khi nhận xác nhận từ mạch.
  - **ESP32 (`BuzzerController` + `BuzzerActuator`):** Kiểm tra lệnh còn hạn, kích hoạt còi **MKE-M03**, đếm `millis()` tự ngắt sau tối đa **3 giây** (hoặc ngắt ngay khi có lệnh dừng), gửi xác nhận lên `agriguard/status/buzzer`.
- **Output:** Còi kêu tối đa 3 giây rồi tự tắt; ô trạng thái còi trên Dashboard cập nhật đúng theo phản hồi thật từ ESP32.

## 2. Điểm cần mở khi Vấn đáp & Kiểm thử lỗi

1. Node `ui-button` (`alert-btn`) → `function` tạo lệnh → `mqtt out` trên Node-RED Editor.
2. File `firmware/src/controllers/BuzzerController.cpp` (kiểm tra hạn lệnh và tự ngắt 3000ms) & `BuzzerActuator.cpp`.
3. Luồng nhận `agriguard/status/buzzer` cập nhật ngược lên Dashboard.
4. **Tình huống thử lỗi:** Bắn gói lệnh có `issuedAtMs` đã quá hạn (hoặc bấm lúc ESP32 mất điện) → xác nhận lệnh cũ bị từ chối và UI không báo ảo là còi đang kêu.
