# NC4 — Lưu lịch sử số đo và sự kiện lên ThingSpeak

Thái Nguyễn Tuấn Kiệt phụ trách NC4. Luồng ghi đi qua `nc4-normalize` → `nc4-queue` → `nc4-thingspeak-http` → `nc4-http-response` rồi quay lại hàng đợi.

## Hàng đợi ưu tiên hai mức

| Ưu tiên | Dữ liệu | Cách xử lý |
| --- | --- | --- |
| Cao | Mưa và mái (Field 3, 4) | Khi độ ướt hoặc vị trí mái thay đổi, lưu cả hai giá trị tại thời điểm nhận bản tin. Nếu cả hai cùng đổi trong một bản tin, chỉ tạo một sự kiện. |
| Cao | Còi (Field 5) | Giữ từng lần bật và tắt. |
| Thấp | Nhiệt độ và độ ẩm (Field 1, 2) | Chỉ giữ mẫu DHT mới nhất. Khi đến lượt, bỏ qua mẫu quá 10 giây. |

Các sự kiện ưu tiên cao dùng chung một hàng đợi FIFO. NC4 gửi từng sự kiện theo thứ tự nhận trước khi gửi mẫu định kỳ. Nếu cảm biến đổi trạng thái liên tục, số đo DHT có thể phải chờ lâu. Mỗi lượt gửi cách phản hồi HTTP trước ít nhất 16 giây, kể cả khi có sự kiện ưu tiên cao.

Ban đầu NC4 lấy khô, mái mở và còi tắt làm mốc so sánh. Bản tin định kỳ không đổi trạng thái chỉ cập nhật giá trị gần nhất. Bản ghi định kỳ có thể kèm trạng thái mưa, mái và còi còn mới để NC8 theo dõi thời lượng mưa.

Hàng đợi RAM chứa tối đa 1.000 sự kiện mưa/mái và 1.000 sự kiện còi. Khi một nhóm đầy, NC4 giữ các sự kiện cũ, từ chối sự kiện mới của nhóm đó và báo `ROOF_QUEUE_FULL` hoặc `BUZZER_QUEUE_FULL`. Bộ đếm `droppedRainEvents`, `droppedRoofEvents` và `droppedBuzzerEvents` ghi nhận từng loại thay đổi bị mất.

## Thời gian và đối soát

- Chỉ chạy một luồng ghi cho kênh. NC4 kiểm tra tên 5 field và đọc mốc cuối của kênh trước khi ghi.
- NC4 chọn bản ghi theo ưu tiên rồi mới cấp `created_at`. Sự kiện dùng giây Node-RED nhận bản tin MQTT. Ví dụ, nếu Node-RED nhận mưa lúc 18:12:13.702 và gửi lúc 18:12:28, biểu đồ hiển thị 18:12:13 nếu mốc đó còn hợp lệ.
- Nếu thời gian trùng hoặc sớm hơn bản ghi trước, NC4 dùng giây ngay sau bản ghi trước. Nếu giây này nằm trong tương lai, NC4 chờ. Giờ nhận gốc chính xác đến mili giây nằm trong `status.receivedAt` và các thuộc tính tương ứng `rainAtMs`, `roofAtMs` hoặc `buzzerReceivedAtMs`.
- Số đo giữ `source: "mqtt"`, `kind: "measurement"`, `seq` và `measuredAtMs` nếu có để NC8 lọc lịch sử.
- Từ lần POST đầu, bản ghi giữ nguyên cho đến khi được xác nhận, kể cả khi có sự kiện ưu tiên cao hơn đến sau. Nếu phản hồi là `0` hoặc không rõ kết quả, NC4 đọc lại theo `created_at` và so khớp `status` trước khi thử lại. Nếu trùng giờ với bản ghi khác, NC4 tạm dừng để kiểm tra.

## Kiểm thử và triển khai

1. Chạy `npm --prefix node-red test` từ thư mục gốc để thử bằng đồng hồ và HTTP giả lập. Bộ kiểm thử cũng so sánh mã Function `nc4-queue` giữa `node-red/flows.json` và `node-red/exports/kiet-flows.json`.
2. **Deploy lại Function hoặc khởi động lại sẽ xóa hàng đợi RAM.** Nếu cần giữ dữ liệu cũ, ngừng cấp thêm bản tin và chờ `queueDepth` về 0, `operation` về `null` trước khi dừng.
3. Chạy `npm --prefix node-red start` để khởi động một phiên Node-RED. Launcher sao lưu flow cục bộ nếu có khác biệt rồi đồng bộ `node-red/flows.json` vào `.runtime/`.
4. Theo dõi `thingspeak-queue-status`. Khi thử mưa và còi trong lúc DHT gửi đều, kiểm tra `eventDepth` (số sự kiện chưa xác nhận), `snapshotPending` (có bản ghi định kỳ đang chờ) và `activePriority` (loại bản ghi đã chốt). Đối chiếu thời gian trong `status` với biểu đồ. Che khóa API khi ghi hình.
