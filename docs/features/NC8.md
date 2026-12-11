# NC8 — Chatbot hỏi đáp thông tin hệ thống (Gemini API)

- **Người phụ trách:** Thái Nguyễn Tuấn Kiệt
- **Trạng thái:** Đã triển khai trong `node-red/exports/kiet-flows.json`, tab `[Kiet] Dev Simulator`, các group NC8.

## 1. Luồng xử lý (Input → Process → Output)

- **Input:** Câu hỏi tự nhiên người dùng nhập vào ô chat (`message-input` + `send-btn`) trên Dashboard.
- **Process:**
  - **Node-RED:** `chatbot-context` nhận số đo MQTT → `chatbot-session` nhận câu hỏi → `chatbot-snapshot` chốt ngữ cảnh → `chatbot-history-request` đọc lịch sử nếu đã bật → `chatbot-request` tạo prompt → `chatbot-http` gọi Gemini → `chatbot-response` lọc kết quả → `chatbot-session` cập nhật hội thoại riêng của trình duyệt.
  - Ghép ngữ cảnh + câu hỏi gửi tới **Gemini API** (lấy khóa qua `env.get("GEMINI_API_KEY")`), giới hạn rõ vai trò chỉ trả lời thông tin giám sát kèm thời điểm dữ liệu, **không phát lệnh điều khiển thiết bị**.
- **Output:** Câu trả lời tự nhiên kèm thời điểm dữ liệu hiển thị trong khung hội thoại (`wireframe-message-container`) trên Dashboard.

## 2. Điểm cần mở khi Vấn đáp & Kiểm thử lỗi

1. Các group NC8 trong tab `[Kiet] Dev Simulator`: luồng gom dữ liệu → snapshot → lịch sử → Gemini → hội thoại.
2. Kiểm tra đối chiếu con số chatbot trả lời khớp đúng số đo trên Dashboard tại thời điểm hỏi.
3. **Tình huống thử lỗi:** Nhập câu rỗng, hỏi khi dữ liệu cảm biến đang quá hạn/chưa có, hoặc ra lệnh *"hãy bật còi đi"* → xác nhận chatbot xử lý an toàn và từ chối điều khiển phần cứng.
