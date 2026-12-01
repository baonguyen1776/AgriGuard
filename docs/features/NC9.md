# NC9 — Xác thực tài khoản và phân quyền (Firebase Auth + Firestore)

- **Người phụ trách:** Nguyễn Phương Gia Bảo
- **Trạng thái:** Kế hoạch thiết kế *(điền cấu trúc collection & luồng kiểm tra phiên sau khi triển khai)*

## 1. Luồng xử lý (Input → Process → Output)

- **Input:** Thông tin email/mật khẩu người dùng nhập vào biểu mẫu Đăng ký (`signup-form`) hoặc Đăng nhập (`signin-form`) trên Dashboard.
- **Process:**
  - **Firebase Auth:** Xác thực đăng ký/đăng nhập và quản lý mật khẩu an toàn (Node-RED không tự lưu mật khẩu thô).
  - **Node-RED Backend (Tab `[Bảo] NC9`) + Firestore:** Xác minh token/phiên đăng nhập phía backend, đối chiếu hồ sơ người dùng và quyền truy cập/điều khiển thiết bị lưu trong **Cloud Firestore**.
- **Output:** Hiển thị trạng thái đăng ký/đăng nhập rõ ràng, bảo vệ quyền xem/thao tác trên Dashboard tương ứng với tài khoản đã xác thực.

## 2. Điểm cần mở khi Vấn đáp & Kiểm thử lỗi

1. Giao diện `signup-form`, `signin-form` và Tab `[Bảo] NC9` xác minh phiên/quyền trên Node-RED Editor.
2. Bảng danh sách tài khoản trên **Firebase Authentication** và cấu trúc collection hồ sơ/quyền trong **Firestore** *(không mở lộ file khóa riêng Service Account)*.
3. **Tình huống thử lỗi:** Nhập sai mật khẩu, email đã tồn tại, hoặc cố bấm nút điều khiển khi chưa đăng nhập / không đủ quyền → xác nhận backend chặn thao tác và báo lỗi đúng nguyên nhân.
