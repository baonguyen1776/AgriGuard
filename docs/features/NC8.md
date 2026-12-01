# NC8 — Chatbot hỏi đáp thông tin hệ thống (Gemini API)

- **Người phụ trách:** Thái Nguyễn Tuấn Kiệt
- **Trạng thái:** Kế hoạch thiết kế *(điền tên node/model thực tế sau khi triển khai)*

## 1. Luồng xử lý (Input → Process → Output)

- **Input:** Câu hỏi tự nhiên người dùng nhập vào ô chat (`message-input` + `send-btn`) trên Dashboard.
- **Process:**
  - **Node-RED (Tab `[Kiệt] NC8`):** Thu thập ngữ cảnh hệ thống gồm số đo mới nhất (nhiệt độ, độ ẩm, trạng thái mái, mốc thời gian cập nhật) và tóm tắt lịch sử gần đây.
  - Ghép ngữ cảnh + câu hỏi gửi tới **Gemini API** (lấy khóa qua `env.get("GEMINI_API_KEY")`), giới hạn rõ vai trò chỉ trả lời thông tin giám sát kèm thời điểm dữ liệu, **không phát lệnh điều khiển thiết bị**.
- **Output:** Câu trả lời tự nhiên kèm thời điểm dữ liệu hiển thị trong khung hội thoại (`wireframe-message-container`) trên Dashboard.

## 2. Điểm cần mở khi Vấn đáp & Kiểm thử lỗi

1. Tab `[Kiệt] NC8` trên Node-RED Editor: luồng gom dữ liệu trạng thái thực tế → `function` tạo prompt Gemini → `http request` → hiển thị tin nhắn.
2. Kiểm tra đối chiếu con số chatbot trả lời khớp đúng số đo trên Dashboard tại thời điểm hỏi.
3. **Tình huống thử lỗi:** Nhập câu rỗng, hỏi khi dữ liệu cảm biến đang quá hạn/chưa có, hoặc ra lệnh *"hãy bật còi đi"* → xác nhận chatbot xử lý an toàn và từ chối điều khiển phần cứng.
