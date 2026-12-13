# Kế hoạch triển khai giai đoạn 2 — Kiệt / AgriGuard

## 1. Mục tiêu và quy ước

Hoàn thiện phần **CB2, NC1, NC4, NC8** của Kiệt: firmware C++, luồng Node-RED, kiểm thử mô phỏng và kết nối cloud thật. Kiệt đã hoàn tất setup giai đoạn 1 và chưa có ESP32 thật.

**Trạng thái:** Đây là kế hoạch triển khai đã trao đổi với Kiệt, không phải biên bản xác nhận các chức năng đã hoàn thành. Việc tạo tài liệu này chưa bao gồm tạo branch hoặc triển khai mã nguồn.

Tuân thủ quy tắc nhóm:

- Kiệt sửa vùng sensor mưa, actuator, controller và các tab `[Kiệt]`; phần DHT11, NC5, NC6, NC9 thuộc Bảo.
- Thay đổi `AppConfig`, `MqttService`, `AgriGuardApp` phải được đề xuất và thống nhất với Bảo trước khi tích hợp.
- Chỉnh flow bằng **Node-RED Editor**, xuất phần Kiệt vào `node-red/exports/kiet-flows.json`. Không sửa tay hoặc ghi đè bản tích hợp `node-red/flows.json` trong giai đoạn phát triển riêng.
- Secret lấy từ cấu hình cục bộ; không đưa vào code, export, log hoặc commit.
- Giữ GPIO ở `-1` đến khi xác minh mạch thật. Phân biệt “logic đã kiểm thử”, “build thành công” và “phần cứng đã kiểm chứng”.
- Không đọc hoặc đưa `docs/PROPOSAL.PDF` vào commit của công việc này.

### 1.1. Quy tắc đặt tên bắt buộc

- Topic, tên trường JSON và Client ID lấy theo [mqtt-contract.md](docs/mqtt-contract.md). Nếu nội dung trong plan khác contract, sửa plan theo contract; không tự tạo namespace khác.
- Topic thử nghiệm của Kiệt được tạo bằng cách thêm `dev-kiet/` vào **trước toàn bộ topic chính**. Chỉ thêm tiền tố topic, giữ nguyên tên trường JSON và giá trị trạng thái theo contract.

| Chức năng | Topic chính | Topic thử nghiệm của Kiệt |
|---|---|---|
| DHT11 | `agriguard/telemetry/dht11` | `dev-kiet/agriguard/telemetry/dht11` |
| Lệnh còi | `agriguard/cmd/buzzer` | `dev-kiet/agriguard/cmd/buzzer` |
| Trạng thái còi | `agriguard/status/buzzer` | `dev-kiet/agriguard/status/buzzer` |
| Trạng thái mái | `agriguard/status/roof` | `dev-kiet/agriguard/status/roof` |

- Giữ Client ID `agriguard-nodered-kiet` cho Node-RED máy Kiệt và `agriguard-esp32-main` cho ESP32 thật.
- Giữ các tên tab trong plan: `[Kiệt] Dev Simulator`, `[Kiệt] CB2 & NC1`, `[Kiệt] NC4`, `[Kiệt] NC8`.
- Giữ tên node giao diện theo [node-red/README.md](node-red/README.md): `alert-btn`, `roof-status`, `message-input`, `send-btn`, `wireframe-message-container`. Khi cần dùng node nhiệt/ẩm có sẵn, giữ nguyên `temperature-value`, `humidnity-value`, kể cả cách viết tên gốc.
- Giữ tên branch tại mục 2.1 và file export `node-red/exports/kiet-flows.json` theo [quy ước export](node-red/exports/README.md).
- Tên lớp và file firmware hiện có được giữ nguyên; tên biến môi trường dùng đúng `node-red/.env.example`. Tên node phụ trợ, page/group/path Dashboard, file mới hoặc biến môi trường bổ sung chưa có quy ước phải được Kiệt xác nhận trước khi tạo, không tự xem tên ví dụ là tên đã chốt.

## 2. Git/GitHub và nền tảng dùng chung

### 2.1. Tách branch và thứ tự bàn giao

Dùng **một branch tập hợp** `feat/kiet` và **branch riêng cho từng chức năng**. Branch tập hợp phục vụ ghép phần Kiệt, chưa phải bản tích hợp chung của nhóm.

Bước đầu:

1. Kiểm tra working tree, fetch `origin`, cập nhật `main` bằng fast-forward; nếu có thay đổi khác thì giữ nguyên và xử lý riêng.
2. Tạo `feat/kiet` từ `main`, đưa file kế hoạch này vào commit và push với upstream.
3. Mỗi branch chức năng được tạo từ phiên bản mới nhất của `feat/kiet`, push lên GitHub và mở PR về branch tập hợp.

| Thứ tự | Branch | Nội dung |
|---|---|---|
| 1 | `feat/kiet-foundation` | Đề xuất giao tiếp, nền kiểm thử C++, tab mô phỏng và Dashboard phát triển |
| 2 | `feat/kiet-cb2` | Còi: firmware, giao diện, mô phỏng lệnh và phản hồi |
| 3 | `feat/kiet-nc1` | Mưa và mái: firmware, giao diện, mô phỏng |
| 4 | `feat/kiet-nc4` | Ghi ThingSpeak, điều tiết và hàng đợi |
| 5 | `feat/kiet-nc8` | Chatbot Gemini và ngữ cảnh dữ liệu |
| 6 | `feat/kiet-integration` | Thay đổi dùng chung đã thống nhất, ghép và kiểm thử phần Kiệt |

Thực hiện tuần tự: ghép PR trước vào branch tập hợp rồi mới tạo branch kế tiếp. Cách này giữ bản `kiet-flows.json` mới nhất xuyên suốt, tránh nhiều branch sửa các bản export khác nhau.

Mỗi PR nêu chức năng, thay đổi giao tiếp, cách kiểm thử, kết quả thực tế và phần còn chờ phần cứng. Stage file cụ thể, rà diff và secret trước khi commit. Khi xung đột flow, giải quyết bằng import/export trong Editor, không merge JSON thủ công.

### 2.2. Mốc thống nhất với Bảo trước khi nối hệ thống

Contract hiện tại được xem là **đã chốt theo xác nhận của Kiệt**. Cập nhật trạng thái tài liệu tương ứng; các bổ sung sau phải được thống nhất với Bảo:

- Giữ các topic và trường JSON hiện có; bổ sung `action: "OFF"` và TTL mặc định `5000ms`.
- `issuedAtMs` dùng Unix epoch milliseconds; bộ đếm tự tắt còi dùng `millis()`. ESP32 cần đồng bộ giờ trước khi nhận ON; chưa có giờ hợp lệ thì từ chối ON, vẫn cho phép OFF hợp lệ.
- Chốt phản hồi còi cho các trường hợp nhận ON/OFF, tự tắt, lệnh hết hạn và chưa đồng bộ giờ; giữ cấu trúc `ringing` và `reason`.
- Mô phỏng dùng `dev-kiet/agriguard/...`; topic tích hợp giữ `agriguard/...`, theo bảng tại mục 1.1. Client ID Node-RED của Kiệt là `agriguard-nodered-kiet`.
- Lệnh còi không retain; mô phỏng phải tắt trước khi chuyển sang thiết bị thật.
- Xác nhận mapping ThingSpeak để Bảo dùng cho NC5:

| Field | Ý nghĩa | Giá trị |
|---|---|---|
| 1 | temperature | Nhiệt độ °C |
| 2 | humidity | Độ ẩm % |
| 3 | rain detected | `1` ướt, `0` khô |
| 4 | roof status | `1` đóng, `0` mở |
| 5 | buzzer status | `1` kêu, `0` tắt |

Góc mái tiếp tục nằm ở `commandedAngleDeg` trong MQTT.

### 2.3. Nền kiểm thử và phần dùng chung

- Tạo tab `[Kiệt] Dev Simulator` bằng Inject/Function/Debug, phát telemetry và trạng thái đúng contract, nhận lệnh còi và mô phỏng phản hồi. Gắn nhãn mô phỏng rõ trên Dashboard phát triển.
- Tạo trang Dashboard riêng cho Kiệt trong cùng `ui-base`, dùng các node cần thiết từ wireframe thông qua Editor; chốt tên page/group/path với Kiệt trước khi tạo theo mục 1.1, tránh thay đổi trang chung khi chưa tích hợp.
- Thêm môi trường test C++ chạy trên máy, dùng lớp thay thế tối thiểu cho API Arduino/phần cứng. Kiểm thử trực tiếp controller sản xuất; không coi bản mô phỏng JavaScript là kiểm chứng C++.
- Kiệt chuẩn bị đề xuất phần chung: Wi-Fi/MQTT TLS, subscribe lệnh, publish JSON, đồng bộ giờ, reconnect có khoảng chờ và điều phối ứng dụng. Không dùng vòng lặp chờ mạng làm dừng logic còi/mái.
- Bảo tiếp tục cung cấp phần DHT11. Các thay đổi chung chỉ ghép sau mốc thống nhất, rồi kiểm tra chung bằng PlatformIO.

## 3. Triển khai theo chức năng

### CB2 — Điều khiển còi

**Firmware**

- `BuzzerActuator` khởi tạo tắt, xuất GPIO đúng cực tính và bảo vệ khi pin chưa cấu hình.
- `BuzzerController` nhận ON/OFF đã kiểm tra hợp lệ, lưu thời điểm bắt đầu và tự tắt sau tối đa `3000ms`.
- ON lặp lại khi đang kêu không kéo dài thời điểm tự tắt; OFF dừng ngay.
- Tầng xử lý MQTT kiểm tra topic, JSON, action, thời điểm và TTL trước khi gọi controller. Lệnh sai hoặc hết hạn không bật còi.
- Phản hồi trạng thái sau nhận lệnh và sau tự tắt; các giá trị `reason` được ghi vào contract.

**Node-RED**

- Tab `[Kiệt] CB2 & NC1` có nút bật, dừng, trạng thái xác nhận và trạng thái chờ.
- Bấm nút tạo payload đúng contract, gửi MQTT không retain. Chỉ đổi trạng thái còi theo phản hồi.
- Sau `5s` không nhận phản hồi, báo chưa có xác nhận; không tự kết luận còi đã bật/tắt.
- Dữ liệu trạng thái quá `10s` được đánh dấu cũ; mất kết nối không hiển thị như thiết bị đang hoạt động bình thường.

**Đạt khi:** ON/OFF, tự tắt, ON lặp, lệnh cũ, JSON sai, mất phản hồi và chưa đồng bộ giờ đều cho kết quả đúng trong test C++/mô phỏng.

### NC1 — Mưa và mái che

**Firmware**

- `RainSensor` đọc tín hiệu theo cực tính cấu hình; không tự gán chân vật lý.
- `ServoActuator` giới hạn góc trong `0–50°`; không xuất PWM khi pin chưa cấu hình.
- `RoofController` đếm thời gian tín hiệu duy trì liên tục: ướt `500ms` đóng về `0°`; khô `30000ms` mở về `50°`. Tín hiệu đổi thì bắt đầu lại bộ đếm tương ứng.
- Trạng thái logic khởi động mặc định là đóng; lệnh cơ khí khởi động phải được kiểm chứng khi có mạch.
- Mái hoạt động cục bộ khi mất mạng. Publish khi mái hoặc trạng thái mưa thay đổi, sau kết nối lại và định kỳ `5s`.

**Node-RED**

- Hiển thị trạng thái mái, góc đã ra lệnh, mưa/khô và thời điểm nhận.
- Ghi rõ góc là góc điều khiển, không phải số đo vị trí thực tế.
- Bổ sung kịch bản mô phỏng ướt/khô liên tục và chập chờn.

**Đạt khi:** kiểm tra các mốc `499/500ms`, `29999/30000ms`, đổi tín hiệu giữa chừng, giới hạn góc và tràn `millis()`; logic mái tiếp tục chạy khi mạng mất.

### NC4 — Ghi lịch sử ThingSpeak

**Luồng và dữ liệu**

- Tab `[Kiệt] NC4` nhận telemetry, trạng thái mái/mưa và còi; kiểm tra kiểu/giá trị, lưu thời điểm nhận.
- Dùng channel và key đã setup. Đối chiếu mapping trước lần ghi đầu; chỉ bật writer của Kiệt khi thử để tránh ghi đôi.
- Telemetry lưu mẫu mới nhất để gửi định kỳ; sự kiện đổi trạng thái vào hàng đợi FIFO. Không tạo sự kiện mới từ heartbeat không đổi.
- Chỉ ghi các field có dữ liệu hợp lệ; không thay dữ liệu thiếu bằng `0`. Ghi nhãn nguồn mô phỏng và thời điểm sự kiện trong metadata `status`.

**Điều tiết và lỗi**

- Một bộ gửi chung cho cả telemetry và sự kiện, tối đa một request đang chạy, khoảng cách tối thiểu `16s`.
- Khi có cả hai loại, xen kẽ một lượt sự kiện và một lượt telemetry để tránh bỏ đói luồng số đo.
- Chỉ bỏ sự kiện khỏi hàng đợi sau khi API xác nhận thành công; HTTP lỗi hoặc kết quả `0` là thất bại.
- Retry theo khoảng `16/32/64s`, tối đa `64s`; giới hạn hàng đợi `500` sự kiện. Khi đầy, báo lỗi rõ và đếm sự kiện bị từ chối, không âm thầm mất dữ liệu.
- Hàng đợi tạm trong RAM đúng phạm vi tài liệu; hiển thị giới hạn mất hàng đợi khi Node-RED khởi động lại.

**Đạt khi:** đối chiếu đủ 5 field, thử dữ liệu mỗi `2s`, sự kiện dồn, HTTP lỗi, phản hồi `0`, hồi phục mạng và đầy hàng đợi; không xóa sự kiện chưa được xác nhận ghi.

### NC8 — Chatbot Gemini

- Tab `[Kiệt] NC8` nhận câu hỏi, gom telemetry và trạng thái mái mới nhất kèm timestamp.
- Đọc lịch sử ThingSpeak của `1h` gần nhất để tạo tóm tắt; nếu truy vấn lỗi hoặc không có dữ liệu thì ghi rõ trong ngữ cảnh.
- Sử dụng key hiện có qua `GEMINI_API_KEY`; chọn một model khả dụng trong tài khoản ở bước kiểm tra kết nối. `GEMINI_MODEL` là tên biến cấu hình đề xuất, chưa có trong `.env.example`; xác nhận với Kiệt trước khi bổ sung.
- Prompt giới hạn vai trò hỏi đáp giám sát, yêu cầu dùng số liệu được cung cấp, nêu thời điểm và tình trạng dữ liệu cũ/thiếu.
- Không nối đầu ra chatbot vào luồng phát lệnh MQTT.
- Hội thoại tách theo client Dashboard; mỗi client chỉ có một yêu cầu đang xử lý. Chặn câu rỗng, giới hạn câu hỏi `1000` ký tự và giữ tối đa `20` tin nhắn mỗi client.
- HTTP timeout `30s`; lỗi API/quota/mạng có thông báo rõ, không tự retry liên tục. Nội dung trả lời hiển thị như văn bản.

**Đạt khi:** trả lời đúng dữ liệu cung cấp; xử lý dữ liệu cũ, thiếu lịch sử, câu rỗng, yêu cầu bật còi, lỗi API và hai trình duyệt đồng thời không lẫn hội thoại.

## 4. Kiểm thử, tích hợp và bàn giao

Mỗi chức năng phải qua test phù hợp rồi mới ghép vào branch tập hợp:

1. **C++ trên máy:** kiểm tra bộ đếm, chuyển trạng thái, lệnh không hợp lệ và giới hạn actuator; build target ESP32 bằng PlatformIO.
2. **Node-RED mô phỏng:** theo dõi payload và trạng thái bằng Debug; thử luồng thành công và lỗi của từng chức năng.
3. **Cloud thật:** xác nhận bản ghi ThingSpeak và câu trả lời Gemini thực tế. Ghi thời điểm, kết quả và nguồn mô phỏng.
4. **Tích hợp cùng Bảo:** thống nhất máy tích hợp; backup flow, import phần hai người, gom một `mqtt-broker` và một `ui-base`, nối các điểm dùng chung. Luồng điều khiển phải đi qua kiểm tra quyền backend NC9 của Bảo trước khi coi là hoàn chỉnh.
5. **Bàn giao:** chỉ máy tích hợp xuất `All flows` vào bản chính sau khi kiểm tra. Mở PR phần Kiệt về `main` để nhóm rà soát; không tự nhập phần chưa kiểm chứng thành kết quả hoàn thành.
6. **Cập nhật tài liệu:** ghi đúng tên hàm/node, topic, cấu hình và kết quả thực tế vào phiếu CB2/NC1/NC4/NC8 cùng hướng dẫn demo.

Những mục chờ ESP32 thật được giữ thành checklist riêng: chân và cực tính GPIO, tín hiệu cảm biến, âm thanh còi, PWM và hành trình servo, nguồn điện, đồng bộ giờ/TLS trên thiết bị, mất mạng thật và thời gian phản hồi toàn hệ thống.
