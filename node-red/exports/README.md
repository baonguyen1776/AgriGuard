# Thư mục xuất Tab riêng từng thành viên (`exports/`)

Thư mục này giúp **Bảo** và **Kiệt** làm việc online song song trên Node-RED mà **không ghi đè và không gây conflict file `../flows.json`**.

## Quy ước đặt tên file

- **`bao-flows.json`**: Chỉ xuất (`Export` -> `Current flow` hoặc các Tab được chọn) phần luồng do **Bảo** phụ trách (`CB1`, `NC5`, `NC6`, `NC9`).
- **`kiet-flows.json`**: Chỉ xuất phần luồng do **Kiệt** phụ trách (`CB2`, `NC1`, `NC4`, `NC8`).

## Nguyên tắc bắt buộc

1. **Khi đang tự làm ở nhà trên nhánh riêng:** Mỗi người chỉ xuất Tab của mình vào đúng file `bao-flows.json` hoặc `kiet-flows.json`. **Không tự ý ghi đè `../flows.json`**.
2. **Không chứa thông tin mật:** Trước khi commit file vào `exports/`, kiểm tra chắc chắn không dán cứng API key, mật khẩu MQTT hay khóa Firebase vào Function/HTTP node (dùng biến môi trường theo `../.env.example`).
3. **Khi ghép bài trên máy tích hợp:** Người giữ máy tích hợp sẽ `Import` file trong `exports/` vào bản chính, gộp chung 1 cấu hình `mqtt-broker` và `ui-base`, kiểm tra chạy thông suốt rồi mới xuất `All flows` cập nhật vào `../flows.json`.
