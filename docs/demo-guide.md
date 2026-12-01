# Kịch bản demo (chuẩn bị)

Với mỗi chức năng, ghi thao tác, kết quả thực tế, file firmware, tab/node Node-RED, thành phần web và cách thử lỗi. Chưa có chức năng nào được xác nhận hoàn thành chỉ từ bộ khung này.

## Chuẩn bị theo người phụ trách

Các chức năng **chưa triển khai**. Các kịch bản dưới đây là kế hoạch kiểm thử/vấn đáp, không phải kết quả đã đạt. Mỗi người trình bày luồng dọc từ đầu vào đến đầu ra của chức năng mình, kể cả chặng dùng chung với bạn còn lại:

- **Bảo:** [CB1 — DHT11](features/CB1.md), [NC5 — đọc lịch sử](features/NC5.md), [NC6 — cảnh báo](features/NC6.md), [NC9 — xác thực/quyền](features/NC9.md).
- **Kiệt:** [CB2 — còi](features/CB2.md), [NC1 — mưa/mái](features/NC1.md), [NC4 — ghi lịch sử](features/NC4.md), [NC8 — chatbot](features/NC8.md).

Mỗi phiếu có input → process → output, tình huống demo/lỗi và điểm cần chỉ khi giảng viên hỏi. Flow Node-RED hiện chỉ là wireframe dự kiến; bổ sung tên node và kết quả thực tế sau khi triển khai.

## Ba giai đoạn chuẩn bị và vấn đáp

1. **GĐ1 — Phiếu làm việc:** đọc phiếu chức năng, chốt người phụ trách, input/output và điều kiện lỗi; sau khi làm thì điền file, hàm, node, topic và cấu hình **đúng thực tế**. Chỗ chưa làm để “chưa xác định”.
2. **GĐ2 — Demo thật:** vận hành mô hình/giao diện và quan sát dữ liệu hoặc trạng thái thực tế theo phiếu; thử một trường hợp lỗi. Ghi kết quả và thời điểm chạy, không tự nhận test đã qua khi chưa chạy.
3. **GĐ3 — Mở code và console dịch vụ:** lần theo sáu điểm kiểm tra trong phiếu; mở đúng file/hàm, flow/node và màn hình cấu hình dịch vụ, đối chiếu với kết quả vừa demo. Che token, mật khẩu, thông tin cá nhân trước khi chia sẻ màn hình.

### Ví dụ cách walkthrough cấu hình (chỉ là kế hoạch)

- **CB1:** mở nơi đặt chu kỳ đọc và kiểm tra giá trị; mở cấu hình topic của node MQTT; chỉ nơi xác định dữ liệu quá 10 giây. Tên file/node/topic điền sau khi có thật.
- **NC5:** mở cấu hình định danh kênh/field đọc lịch sử trên ThingSpeak và node truy vấn; chọn 1 giờ/24 giờ, đối chiếu thời gian biểu đồ. Không để lộ API key.
- **NC9:** mở Firebase Auth để giới thiệu cơ chế tài khoản, Firestore để chỉ cấu trúc quyền, và code/flow xác minh quyền phía server. IAM cho cộng tác viên dự án khác với quyền thiết bị của từng người dùng ứng dụng.

Các màn hình và thiết lập trên **chưa được cấu hình hoặc kiểm thử bởi bộ tài liệu này**. Flow Node-RED hiện là wireframe, không tự chạy; quyền sở hữu cấu hình dùng chung cần nhóm thống nhất.
