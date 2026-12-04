# Tech Stack tổng thể — Lý do lựa chọn, Ưu nhược điểm & Giải pháp khắc phục

Tài liệu này tổng hợp toàn bộ công nghệ sử dụng trong dự án **AgriGuard**, phục vụ trực tiếp cho việc viết **Báo cáo cuối kỳ** và trả lời các câu hỏi phản biện của giảng viên khi **Vấn đáp**.

---

## Sơ đồ kiến trúc công nghệ tổng quan

```text
[DHT11 / Cảm biến mưa / Còi / Servo SG90]
                   │
                   ▼ (GPIO / PWM - 3.3V / 5V)
      [Vietduino ESP32 - C++ OOP]         (PlatformIO, non-blocking millis())
                   │
                   ▼ (MQTT over TLS - Port 8883)
         [EMQX Cloud Serverless]          (Tài khoản riêng, Spend Limit = $0)
                   │
                   ▼ (MQTT over TLS - Port 8883)
  [Node.js + Node-RED + FlowFuse Dashboard 2.0]
     ├── ThingSpeak REST API              (NC4: Ghi lịch sử | NC5: Vẽ biểu đồ 1h/24h)
     ├── Pushsafer HTTP API               (NC6: Cảnh báo đẩy về điện thoại)
     ├── Google Gemini API                (NC8: Chatbot hỏi đáp số liệu tự nhiên)
     └── Firebase Auth + Cloud Firestore  (NC9: Đăng ký/đăng nhập & phân quyền DB)
```

---

## 1. Tầng Phần cứng & Vi điều khiển (Hardware Layer)

### Thành phần sử dụng
- **Board trung tâm:** **Vietduino ESP32** (`CB1`, `CB2`, `NC1`).
- **Thiết bị Input / Output:**
  - `CB1` (Bảo): Cảm biến nhiệt độ & độ ẩm **DHT11 MKE-S14**.
  - `CB2` (Kiệt): Còi báo động **Buzzer MKE-M03**.
  - `NC1` (Kiệt): Bộ **Cảm biến mưa (Rain Water Sensor)** + Động cơ **Servo SG90**.

### Lý do chọn (So với Arduino Uno / ESP8266)
- **So với Arduino Uno R3:** Uno không có Wi-Fi tích hợp, không thể tự kết nối MQTT qua Internet nếu không gắn thêm module rời phức tạp.
- **So với ESP8266:** ESP32 có vi xử lý 2 nhân (240 MHz), RAM lớn (320 KB) và nhiều kênh PWM phần cứng — đủ sức duy trì kết nối mã hoá **TLS (`8883`)** của EMQX Cloud cùng lúc với điều khiển xung Servo và đọc cảm biến mà không bị treo hay thiếu RAM.
- Bộ 4 thiết bị Input/Output hoàn toàn **đôi một khác nhau**, tuân thủ đúng quy định chấm điểm của học phần `PHY00007`.

### Ưu điểm & Nhược điểm

| Ưu điểm | Nhược điểm thực tế | Cách nhóm khắc phục |
| --- | --- | --- |
| Tích hợp sẵn Wi-Fi ổn định, tương thích tốt hệ module MakerEdu trên lớp, hỗ trợ cả nguồn `3.3V` và `5V`. | 1. Chân đọc GPIO của ESP32 chỉ chịu mức logic `3.3V` (đưa `5V` vào dễ hỏng chân).<br>2. Servo SG90 khi bị kẹt cơ khí sẽ kéo dòng lớn gây sụt áp reset mạch. | 1. Cấp nguồn `3.3V` cho bo so sánh mưa để chân `DO` trả về đúng `3.3V`.<br>2. Thiết kế mái nhẹ, truyền lực qua tay đòn và khóa giới hạn góc quay an toàn `0–50°` trong `ServoActuator` / `AppConfig.h`. |

---

## 2. Tầng Firmware Nhúng (Embedded Software Layer)

### Thành phần sử dụng
- **Ngôn ngữ & Framework:** **C++ (Arduino Framework)** biên dịch bằng **PlatformIO** trên VS Code.
- **Kiến trúc phần mềm:** **OOP phân tầng** (`sensors/`, `actuators/`, `controllers/`, `comm/`, `app/`).

### Lý do chọn (So với Arduino IDE thuần)
- Arduino IDE thường gom code vào một file `.ino` dài, khó áp dụng OOP nhiều lớp và dễ lệch phiên bản thư viện giữa máy của Bảo và máy của Kiệt.
- PlatformIO quản lý cấu hình tập trung qua `platformio.ini`, cho phép chia nhỏ từng lớp thành cặp `.h/.cpp` riêng biệt để hai thành viên làm việc trên nhánh Git độc lập mà không đụng file nhau.

### Ưu điểm & Nhược điểm

| Ưu điểm | Nhược điểm thực tế | Cách nhóm khắc phục |
| --- | --- | --- |
| 1. **Đúng chuẩn SRP & Composition:** tách riêng đọc chân cứng (`sensors`), xuất xung (`actuators`), đếm thời gian nghiệp vụ (`controllers`) và điều phối (`AgriGuardApp`).<br>2. **Không chặn luồng (`non-blocking`):** dùng `millis()` thay `delay()` nên đọc DHT11 mỗi 2s, lọc mưa 0.5s và tắt còi sau 3s chạy song song mượt mà. | 1. Nhiều file hơn kiểu viết 1 file `.ino` đơn giản.<br>2. Chương trình C++ nạp xuống vi điều khiển không thể đọc file `.env` lúc chạy như ứng dụng Web. | 1. Dựng sẵn khung sườn biên dịch chuẩn tại `firmware/src/`.<br>2. Dùng mẫu `Secrets.example.h` để mỗi máy tự tạo `Secrets.h` cục bộ (đã chặn bởi `.gitignore`), tránh lộ mật khẩu Wi-Fi/MQTT lên GitHub. |

---

## 3. Tầng Truyền thông IoT (Transport / Messaging Layer)

### Thành phần sử dụng
- **Giao thức:** **MQTT over TLS** (Port `8883`).
- **MQTT Broker (`Server`):** **EMQX Cloud (Gói Serverless Free — đặt Spend Limit = \$0)**.

### Lý do chọn (So với Mosquitto cài máy, Public Broker và HiveMQ Cloud)
- **So với Mosquitto cài trên laptop (`localhost`):** Cài local chỉ chạy trong cùng 1 mạng Wi-Fi — hai thành viên ngồi ở 2 nhà không nối chung được, và khi lên lớp phát 4G điện thoại bị đổi IP sẽ phải sửa code nạp lại mạch ngay buổi thi.
- **So với Public Broker (`broker.emqx.io` / `broker.hivemq.com` / `test.mosquitto.org` port `1883`):** Server công cộng không có mật khẩu, dễ quá tải và có nguy cơ trùng tên topic với nhóm khác đang demo cùng phòng.
- **So với HiveMQ Cloud Serverless:** Gói Serverless Free của HiveMQ ngừng hoạt động (EOL) vào ngày `31/12/2026` (ngay đợt bảo vệ đồ án cuối kỳ). Trong khi đó **EMQX Cloud Serverless** vẫn miễn phí vĩnh viễn không cần thẻ tín dụng (`1 triệu phút kết nối` + `1 GB/tháng` khi đặt `Spend Limit = 0`), có **Username/Password riêng** trên cổng `8883` (TLS).

### Ưu điểm & Nhược điểm

| Ưu điểm | Nhược điểm thực tế | Cách nhóm khắc phục |
| --- | --- | --- |
| Độ trễ cực thấp, gói tin JSON gọn nhẹ, kết nối xuyên mạng giữa nhà Bảo – nhà Kiệt – phòng thi 4G mà không cần đổi cấu hình IP. | 1. Phụ thuộc mạng Internet: mất Wi-Fi thì lệnh từ Web không xuống được mạch.<br>2. Trùng `Client ID` giữa nhiều máy sẽ đá văng kết nối nhau; lệnh cũ tồn đọng có thể làm còi kêu nhầm. | 1. Logic đóng/mở mái `NC1` xử lý tự động cục bộ ngay trên ESP32 kể cả khi đứt mạng.<br>2. Đặt `Client ID` riêng cho từng máy; lệnh còi `CB2` gắn hạn `ttlMs` (không bật `retain`) và UI chỉ đổi trạng thái khi nhận xác nhận từ mạch. |

---

## 4. Tầng Backend Điều phối & Giao diện Web (Application & UI Layer)

### Thành phần sử dụng
- **Runtime & Backend:** **Node.js + Node-RED**.
- **Giao diện người dùng:** **`@flowfuse/node-red-dashboard` (`1.36.0` — Dashboard 2.0)**.

### Lý do chọn
- Bám sát chương trình học, kết hợp cả xử lý luồng sự kiện Backend (MQTT, REST API, kiểm tra ngưỡng) lẫn giao diện người dùng (`/dashboard`) trong cùng một tiến trình, giúp nhóm 2 người hoàn thiện trọn vẹn 8 chức năng đúng tiến độ.
- Chọn **`@flowfuse/node-red-dashboard` (Dashboard 2.0 nền Vue/Vuetify)** thay cho gói `node-red-dashboard` cũ đã ngừng phát triển (deprecated).

### Ưu điểm & Nhược điểm

| Ưu điểm | Nhược điểm thực tế | Cách nhóm khắc phục |
| --- | --- | --- |
| Trực quan hóa đường đi dữ liệu rất rõ khi bảo vệ đồ án (mở cửa sổ `Debug` thấy ngay gói tin tại từng chặng); tích hợp nhanh biểu đồ, nút nhấn, form và gọi HTTP. | Node-RED gom toàn bộ sơ đồ kéo thả và toạ độ vào một file `flows.json` duy nhất — rất dễ xung đột nếu hai người cùng sửa và `git merge` thủ công. | Chia Tab riêng theo thành viên, xuất từng phần vào `node-red/exports/` (`bao-flows.json`, `kiet-flows.json`) rồi mới ghép trên 1 Máy Tích Hợp theo quy trình tại [setup-guide.md](setup-guide.md); khóa bí mật đọc qua `env.get(...)`. |

---

## 5. Tầng Dịch vụ Đám mây & AI (Cloud & Third-Party Services)

| Chức năng | Công nghệ lựa chọn | Lý do chọn & Ưu điểm | Nhược điểm thực tế | Cách nhóm khắc phục |
| --- | --- | --- | --- | --- |
| **`NC4` & `NC5`**<br>Lưu & Đọc lịch sử | **ThingSpeak** | Nền tảng IoT Cloud chuyên cho dữ liệu chuỗi thời gian; tách riêng `Write API Key` (Kiệt ghi ở `NC4`) và `Read API Key` (Bảo đọc vẽ biểu đồ 1h/24h ở `NC5`, đạt mức điểm Chart 1.5đ). | Gói miễn phí giới hạn tốc độ ghi **tối thiểu 15 giây / bản tin**, trong khi cảm biến `DHT11` gửi số đo mỗi **2 giây**. | Tại Tab `NC4`, Node-RED điều tiết nhịp gửi ($\ge 15\text{s}$), tách luồng số đo/sự kiện và xếp hàng đợi tạm khi rớt mạng để không bị ThingSpeak từ chối (`0`). |
| **`NC6`**<br>Thông báo điện thoại | **Pushsafer** | Thay thế miễn phí cho **IFTTT Webhooks** (hiện đã chuyển sang gói thu phí Pro); gửi HTTP POST đơn giản từ Node-RED đẩy thông báo thẳng tới ứng dụng iOS/Android. | Tài khoản miễn phí giới hạn tổng số lượt gọi API tặng kèm ban đầu; nếu bắn mỗi 2s theo nhịp DHT11 sẽ cạn sạch lượt rất nhanh. | Cài đặt cơ chế **chống bắn lặp (cooldown / hysteresis)** trong Function node `NC6`: khi đã báo vượt ngưỡng thì tạm khóa cho tới hết thời gian chờ hoặc khi nhiệt/ẩm về mức an toàn. |
| **`NC8`**<br>Chatbot hệ thống | **Google Gemini API** | Có gói miễn phí trên Google AI Studio, xử lý tiếng Việt tự nhiên mượt mà để đạt mức điểm tối đa của yêu cầu Chatbot sinh văn bản (1.5đ). | Mô hình ngôn ngữ có thể tự suy diễn số liệu khi thiếu dữ liệu, hoặc người dùng nhắn câu gài lệnh điều khiển phần cứng. | Đính kèm trực tiếp số đo mới nhất + lịch sử + mốc thời gian vào Prompt; khóa vai trò chỉ trả lời thông tin giám sát và **tách rời hoàn toàn khỏi luồng phát lệnh MQTT**. |
| **`NC9`**<br>Xác thực & Phân quyền | **Firebase Auth + Cloud Firestore** | Đạt mức điểm tối đa của `NC9` (1.5đ — lưu tài khoản trên Database thực thụ thay vì file/Google Sheet); Firebase Auth quản lý băm mật khẩu chuẩn bảo mật, Firestore lưu hồ sơ và quyền thiết bị. | Giao diện Node-RED Dashboard chia sẻ trạng thái qua WebSocket, nếu chỉ ẩn/hiện nút bấm bằng CSS/UI phía trình duyệt sẽ không chặt chẽ. | Xác minh token/phiên đăng nhập từ Firebase Auth và kiểm tra quyền người dùng trên Firestore ngay tại luồng xử lý Backend của Node-RED trước khi cho phép thực thi thao tác. |
