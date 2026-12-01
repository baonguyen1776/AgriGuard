# Hướng dẫn thiết lập và quy trình làm việc nhóm (Bảo & Kiệt)

> **Trạng thái tài liệu:** Đây là hướng dẫn chuẩn bị và quy ước phối hợp cho đồ án AgriGuard, không phải biên bản xác nhận các bước cài đặt hay kết nối phần cứng đã hoàn tất.

---

## Tổng quan: Nhóm 2 người làm chung Node-RED + ESP32 như thế nào?

Với dự án dùng chung **ESP32 (C++ OOP)** và **Node-RED**, hai bạn **không cần ngồi chung 1 máy từ đầu đến cuối**, nhưng cũng **không thể cùng mở 1 trang Node-RED kéo thả đè lên nhau** hoặc dùng `git merge` trộn thủ công file `node-red/flows.json` (vì file JSON chứa toạ độ `x, y` của từng khối, trộn tay sẽ hỏng ngay).

Mô hình chuẩn của nhóm gồm **80% làm online độc lập ở nhà + 20% ghép bài trên máy tích hợp**:

```text
[Chốt chung mqtt-contract.md + tên biến trong .env.example]
                │
       ┌────────┴────────┐
       ▼                 ▼
  [Máy của Bảo]     [Máy của Kiệt]      <-- Làm ONLINE ở nhà trên nhánh Git riêng
  - Code C++ CB1    - Code C++ CB2, NC1     (Ai không giữ mạch dùng node Inject giả lập)
  - Tab Node-RED    - Tab Node-RED
    CB1,NC5,NC6,NC9   CB2,NC1,NC4,NC8
  - Xuất riêng ra:  - Xuất riêng ra:
    exports/          exports/
    bao-flows.json    kiet-flows.json
       │                 │
       └────────┬────────┘
                ▼
     [1 Máy Tích Hợp Chính]             <-- Call share màn hình / ngồi chung để ghép bài
     - Merge code C++ vào AgriGuardApp
     - Import bao-flows + kiet-flows
     - Gom chung 1 mqtt-broker & 1 ui-base
     - Test thông luồng -> Xuất All flows
       ghi vào node-red/flows.json
                │
                ▼
     [Đồng bộ lại cho cả 2 máy]         <-- Cả 2 laptop đều chạy được full hệ thống khi đi thi
```

---

## Giai đoạn 1: Chuẩn bị môi trường lần đầu (Mỗi bạn tự làm trên máy mình)

1. **Mở dự án đúng chuẩn:**
   - Clone repo về máy, mở bằng file `AgriGuard.code-workspace` trên VS Code.
   - Đọc qua [README.md](../README.md) và [feature-map.md](feature-map.md) để nắm phần việc của mình.

2. **Cài đặt công cụ (Thống nhất cùng phiên bản giữa Bảo và Kiệt):**
   - Cài **Node.js LTS** và **Node-RED** (ghi lại đúng số phiên bản thực tế của hai máy để đối chiếu).
   - Cài đúng gói giao diện Dashboard trong thư mục chạy Node-RED (`~/.node-red`):
     ```bash
     cd ~/.node-red
     npm install @flowfuse/node-red-dashboard@1.36.0
     ```
   - Cài extension **PlatformIO IDE** trên VS Code để biên dịch `firmware/`.

3. **Tạo file cấu hình mật cục bộ (Tuyệt đối không đẩy lên Git):**
   - **Cho Firmware ESP32:** Copy `firmware/include/Secrets.example.h` thành `firmware/include/Secrets.h` rồi điền Wi-Fi, tài khoản MQTT. (File `Secrets.h` đã được chặn tự động trong `.gitignore`).
   - **Cho Node-RED:** Xem danh sách tên biến trong `node-red/.env.example`, tạo file `.env` cục bộ (hoặc nạp biến môi trường khi chạy Node-RED). Trong Function node, luôn lấy khóa bằng `env.get("TEN_BIEN")` thay vì dán trực tiếp API key vào code.
   - Chia sẻ các khóa thật (MQTT, ThingSpeak, Pushsafer, Gemini, Firebase service account) qua kênh nhắn tin riêng an toàn; không chụp ảnh màn hình lộ key đưa vào báo cáo.

4. **Chạy thử bản giao diện khung (Wireframe) lần đầu:**
   - Khởi động `node-red` trên máy cá nhân, mở trình duyệt vào Editor (`http://127.0.0.1:1880`).
   - Vào Menu → **Import** → chọn file `node-red/flows.json` (nên thử trên môi trường trống lần đầu).
   - Kiểm tra không báo lỗi thiếu node lạ, bấm **Deploy** và mở `http://127.0.0.1:1880/dashboard` xác nhận khung giao diện hiển thị bình thường.

---

## Giai đoạn 2: Làm việc Online hàng ngày (Phân vùng không đụng nhau)

### 1. Bảng phân vùng file để không bị Git Conflict

Trước khi code, hai bạn chốt tên topic và mẫu gói tin JSON trong [mqtt-contract.md](mqtt-contract.md). Sau đó mỗi người tạo nhánh riêng (`feat/bao-...`, `feat/kiet-...`) và chỉ chạm vào vùng của mình:

| Thành viên | Chức năng | Vùng sửa trong `firmware/` (C++ OOP) | Vùng làm trong `node-red/` |
| --- | --- | --- | --- |
| **Bảo** | `CB1`, `NC5`, `NC6`, `NC9` | `src/sensors/DhtSensor.h/.cpp` | Tạo Tab riêng `[Bảo] ...` → Xuất ra `node-red/exports/bao-flows.json` |
| **Kiệt** | `CB2`, `NC1`, `NC4`, `NC8` | `src/sensors/RainSensor.*`, `src/actuators/*`, `src/controllers/*` | Tạo Tab riêng `[Kiệt] ...` → Xuất ra `node-red/exports/kiet-flows.json` |
| **Dùng chung** | Điều phối & tích hợp | `include/AppConfig.h`, `src/comm/MqttService.*`, `src/app/AgriGuardApp.*` | `node-red/flows.json` *(chỉ cập nhật ở bước ghép bài)* |

### 2. Mẹo làm ở nhà khi chỉ có 1 bộ mạch ESP32 thật

- Người **không cầm mạch ESP32** dùng ngay node **`Inject`** trong Node-RED để bắn gói JSON giả lập đúng cấu trúc đã chốt (ví dụ `{"temp": 31.5, "hum": 72, "ts": 1700000000}`) vào luồng của mình và theo dõi đầu ra bằng node **`Debug`**.
- Các chức năng đám mây và giao diện (`NC4`, `NC5`, `NC6`, `NC8`, `NC9`) đều phát triển và kiểm thử hoàn chỉnh online bằng cách này trước khi ghép mạch thật.

### 3. Quy tắc sống còn khi 2 máy cùng nối vào 1 MQTT Broker

- **Đặt `MQTT Client ID` khác nhau cho từng thiết bị/máy:**
  - Mạch ESP32: `agriguard-esp32-main`
  - Node-RED máy Bảo: `agriguard-nodered-bao`
  - Node-RED máy Kiệt: `agriguard-nodered-kiet`
  *(Nếu hai máy để trùng Client ID, Broker sẽ liên tục ngắt kết nối máy vào trước).*
- **Tách môi trường thử nghiệm:** Khi cả hai cùng bật Node-RED ở nhà, tạm tắt (Disable) luồng ghi ThingSpeak thật / bắn Pushsafer thật trên máy không phụ trách, hoặc dùng nhánh topic thử nghiệm riêng (`agriguard/dev-bao/...`) để tránh ghi đúp dữ liệu rác lên Cloud, tốn lượt Pushsafer hoặc kích hoạt còi ngoài ý muốn.

---

## Giai đoạn 3: Quy trình Ghép bài (Integration) chuẩn không mất code

Thống nhất chọn **1 laptop làm Máy Tích Hợp Chính** (ưu tiên máy sẽ mang đi cắm mô hình demo). Mỗi khi hoàn thành một chặng chức năng:

1. **Xuất phần việc cá nhân:**
   - Bảo và Kiệt trên Node-RED của mình bấm Menu → **Export** → chọn **`Current flow`** (chỉ xuất đúng Tab chức năng của mình, **không** chọn `All flows`) → lưu vào `node-red/exports/bao-flows.json` (hoặc `kiet-flows.json`).
   - Kiểm tra `git diff` chắc chắn không lộ mật khẩu/API key, sau đó `commit` và `push` nhánh của mình lên GitHub.

2. **Ghép Firmware C++ trên Máy Tích Hợp:**
   - Merge code C++ của hai nhánh, nối lời gọi hàm vào bộ điều phối `firmware/src/app/AgriGuardApp.cpp` và chạy kiểm tra biên dịch:
     ```bash
     ~/.platformio/penv/bin/pio run -d firmware
     ```

3. **Ghép Node-RED trên Máy Tích Hợp (nên gọi Discord share màn hình cùng xem):**
   - Trước khi ghép, xuất một bản dự phòng (backup) ra ngoài thư mục repo phòng khi thao tác nhầm.
   - Bấm **Import** file mới từ `node-red/exports/` vào Node-RED của máy tích hợp.
   - **Kiểm tra chống đúp Config Node (Rất quan trọng):** Mở tab **Configuration nodes** (biểu tượng bánh răng góc phải Editor), kiểm tra xem sau khi Import có bị sinh thêm bản sao của `mqtt-broker` hoặc `ui-base` không. Nếu bị đúp, nhấp vào các node mới sửa lại cho trỏ hết về **1 broker chung** và **1 `ui-base` chung**, rồi xóa các config node thừa.
   - Nối dây dữ liệu vào các thành phần hiển thị trên Dashboard, bấm **Deploy** và kiểm tra toàn bộ luồng.

4. **Xuất bản chuẩn duy nhất lên nhánh `main`:**
   - Khi máy tích hợp đã chạy ổn định cả phần của Bảo lẫn Kiệt: chọn Menu → **Export** → **`All flows`** → định dạng JSON đẹp (Formatted) → ghi đè vào `node-red/flows.json`.
   - Soát lại diff lần cuối (đảm bảo không lọt secret) → `commit` và `push` lên `main`.

5. **Đồng bộ ngược về máy đồng đội:**
   - Thành viên còn lại `git pull` nhánh `main` về → sao lưu flow cũ → xóa các tab cũ trong Editor để tránh trùng lặp → **Import** bản `node-red/flows.json` vừa pull về → gắn lại credentials cục bộ nếu cần → bấm **Deploy** kiểm tra chạy giống hệt máy tích hợp.

---

## Giai đoạn 4: Kiểm tra mạch ESP32 & Checklist bàn giao trước Vấn đáp

### Lưu ý trước khi nạp mạch thật (`firmware/`)

- Cấu hình `esp32dev` trong `firmware/platformio.ini` và các chân `-1` trong `firmware/include/AppConfig.h` hiện chỉ là khung chờ.
- Trước khi cắm cáp nạp lên **Vietduino ESP32**, bắt buộc đối chiếu thực tế:
  1. Đúng board profile và cổng Serial.
  2. Đúng chân GPIO và mức điện áp cho từng linh kiện (DHT11 MKE-S14, còi MKE-M03, Servo SG90, mạch cảm biến mưa).
  3. Giới hạn góc quay cơ khí của Servo SG90 (`0–50°` theo thiết kế) trên mô hình trước khi lắp thanh truyền vào mái che để không kẹt cháy servo.

### Checklist tự kiểm tra trên CẢ HAI laptop trước ngày Demo

*(Chỉ đánh dấu `[x]` sau khi từng bạn đã tự tay thực hiện trên máy của mình)*

- [ ] Đã cài đúng phiên bản Node.js, Node-RED, `@flowfuse/node-red-dashboard` đã thống nhất và biên dịch thành công `firmware/` bằng PlatformIO.
- [ ] Đã tự tạo `firmware/include/Secrets.h` và cấu hình biến môi trường Node-RED theo `node-red/.env.example` mà không làm lộ secret vào Git.
- [ ] Đã Import bản tích hợp mới nhất `node-red/flows.json` và tự chạy thử được giao diện `/dashboard` trên chính laptop của mình.
- [ ] Hiểu và tự mở chỉ bài được khi giảng viên hỏi bất kỳ khâu nào thuộc chức năng mình phụ trách:
  - **Phần cứng & OOP:** Mở VS Code chỉ đúng lớp trong `firmware/src/` (`sensors/`, `actuators/`, `controllers/`, `app/`).
  - **Xử lý & Giao diện:** Mở **Node-RED Editor trên trình duyệt** chỉ đúng Tab, mở `MQTT node`, `Function node`, cửa sổ `Debug` và `UI node` *(không mở file `flows.json` thô để đọc code)*.
  - **Dịch vụ Cloud:** Mở trang quản trị ThingSpeak / Firebase / Pushsafer đối chiếu kết quả thực tế (che khóa bí mật khi chiếu màn hình).
