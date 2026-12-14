# NC9 — Xác thực tài khoản và phân quyền (Firebase Auth + Firestore)

- **Người phụ trách:** Nguyễn Phương Gia Bảo
- **Trạng thái:** Đã triển khai luồng tài khoản trong tab `[Bảo] AgriGuard`, xuất tại `node-red/exports/bao-flows.json`. Bảo đã xác nhận đăng ký tạo hồ sơ Firestore và đăng nhập chuyển Dashboard; phần khôi phục F5 đang được rà soát bằng kiểm thử offline. **Chưa hoàn tất bảo vệ dữ liệu Dashboard và quyền gửi lệnh thiết bị.**

## 1. Luồng xử lý (Input → Process → Output)

- **Input:** Thông tin email/mật khẩu người dùng nhập vào biểu mẫu Đăng ký (`signup-form`) hoặc Đăng nhập (`signin-form`) trên Dashboard.
- **Process:**
  - **Firebase Auth:** Xác thực đăng ký/đăng nhập và quản lý mật khẩu an toàn (Node-RED không tự lưu mật khẩu thô).
  - **Node-RED Backend (Tab `[Bảo] AgriGuard`) + Firestore:** Gọi Firebase Auth REST để xác thực; dùng ID token đọc/tạo hồ sơ `users/<UID>` qua Firestore REST. Hồ sơ có `email`, `role: "operator"`, `allowControl` kiểu boolean và `createdAt` kiểu timestamp. Không dùng `firebase-admin` hay Service Account, không lưu mật khẩu thô.
  - **Phiên:** tạo mã ngẫu nhiên 32 byte bằng `crypto`, gửi riêng cho socket đã xác thực. Tab lưu mã trong `sessionStorage`; server lưu bản băm SHA-256 và dữ liệu phiên trong `flow.nc9SavedSessions`, ánh xạ socket hiện tại ở `flow.nc9Sessions`. Socket mất kết nối chỉ bị xoá ánh xạ; mã khôi phục còn hiệu lực đến khi đăng xuất/hết hạn. Giới hạn bằng thời hạn Firebase trả về, tối đa 3600 giây trừ 30 giây dự phòng; khôi phục không gia hạn phiên. Chưa có refresh token hoặc giữ phiên qua restart Node-RED.
- **Output hiện có:** lỗi ngay trong form, liên kết Đăng ký/Đăng nhập, điều hướng riêng từng trình duyệt và nút Đăng xuất trên thanh tiêu đề. `NC9 - Kiểm tra khi mở` chỉ thực hiện điều hướng theo phiên, không phải lớp phân quyền dữ liệu/lệnh hoàn chỉnh.

## Giới hạn và phần tích hợp còn lại

- Dashboard mặc định phát dữ liệu cho mọi client kết nối; ẩn sidebar hoặc chuyển trang không chặn người dùng tự truy cập HTTP/WebSocket. Chưa được triển khai công khai như một Dashboard đã bảo vệ dữ liệu.
- Khi tích hợp phần còi/thiết bị của Kiệt, backend phải kiểm tra phiên còn hạn và `allowControl === true` trước khi gửi lệnh. Hiện chưa có đường điều khiển thiết bị được bảo vệ bởi NC9.
- `allowControl: false` vẫn cho đăng nhập xem giao diện; không được dùng quyền đăng nhập thay cho quyền điều khiển. Quyền đang lưu theo phiên cần cơ chế làm mới/thu hồi khi triển khai thay đổi quyền tức thời.
- Giữ Include Client Data và Accept Client Data cho `ui-template` / `ui-control`. Không gửi token vào Debug, chart, notification hay thông điệp broadcast; không dùng `clientId` công khai thay cho bằng chứng phiên.
- `sessionStorage` chỉ phục vụ phiên trong tab và có thể bị chặn bởi cài đặt trình duyệt; không phải cơ chế ghi nhớ nhiều ngày hoặc cookie HttpOnly. Mã khôi phục là bearer token, cần bảo vệ giao diện khỏi XSS và dùng HTTPS khi triển khai ngoài máy cục bộ.

## 2. Điểm cần mở khi Vấn đáp & Kiểm thử lỗi

1. `signup-form`, `signin-form`, `NC9 - Kiểm tra phiên đăng nhập`, `NC9 - Giữ phiên trình duyệt`, `NC9 - Kiểm tra khi mở` và `NC9 - Xoá phiên`.
2. Bảng danh sách tài khoản trên **Firebase Authentication** và cấu trúc collection hồ sơ/quyền trong **Firestore**; không mở lộ token/khóa trong lúc trình bày.
3. **Kiểm thử offline trước commit:** đối chiếu export/runtime, biên dịch Function/template scripts và mô phỏng lưu phiên, mất kết nối, F5 với cả hai thứ tự sự kiện, hết hạn, mã giả, nhiều socket và đăng xuất thu hồi mã. Không gọi Firebase/Pushsafer thật khi chạy các kiểm tra này.
4. **Cần kiểm thử giao diện thực tế:** đăng nhập → F5 hai lần → Đăng xuất → thử mở URL Dashboard. Không tuyên bố bài test này đã chạy lại chỉ dựa trên kết quả offline.
5. **Cần kiểm thử khi tích hợp lệnh thiết bị:** cố gửi lệnh khi chưa đăng nhập, hết phiên hoặc `allowControl: false` và xác nhận backend từ chối. Đây là công việc còn lại, chưa được ghi nhận là đã đạt.
