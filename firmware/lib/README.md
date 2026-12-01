# External Private Libraries

Thư mục `lib/` của PlatformIO chỉ dùng khi cần nhúng thủ công thư viện bên thứ 3 không có trên Registry (ưu tiên khai báo thư viện chuẩn qua `lib_deps` trong `platformio.ini`).

Toàn bộ các lớp OOP nghiệp vụ của AgriGuard được phân tầng trực tiếp trong `src/` (`app/`, `sensors/`, `actuators/`, `controllers/`, `comm/`) để tránh lỗi Library Dependency Finder và không gây xung đột Git khi làm nhóm.
