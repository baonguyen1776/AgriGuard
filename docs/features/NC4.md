# NC4 — Lưu lịch sử số đo và sự kiện lên ThingSpeak

Thái Nguyễn Tuấn Kiệt phụ trách NC4 trong tab `[Kiet] AgriGuard`. Luồng ghi đi qua `nc4-normalize` → `nc4-queue` → `nc4-thingspeak-http` → `nc4-http-response` rồi quay lại hàng đợi.

## Dữ liệu và lịch gửi

| Dữ liệu | Field | Khi đang chờ gửi |
| --- | --- | --- |
| Nhiệt độ và độ ẩm | 1 và 2 | Mỗi 20 giây chọn mẫu DHT mới nhất nhận trong 10 giây qua. Mẫu mới thay mẫu chưa gửi. |
| Mưa và mái | 3 và 4 | Giữ trạng thái mới nhất trong một bản ghi chưa gửi. Các lần đổi trung gian có thể bị gộp, kể cả đổi vị trí mái. |
| Còi | 5 | Giữ thứ tự sự kiện. Heartbeat không đổi trạng thái không tạo bản ghi mới. |

Khi cả hai nhóm cùng chờ, sau mỗi lần ghi được xác nhận, NC4 ưu tiên nhóm còn lại (sự kiện mái/còi hoặc số đo). Nếu chỉ còn một nhóm thì dùng luôn lượt kế tiếp. NC4 chờ tối thiểu 16 giây sau mỗi phản hồi HTTP. Khi liên tục có cả hai nhóm, khoảng cách giữa hai lượt ghi số đo thường là 32 giây cộng thời gian HTTP và chờ tick. Lỗi mạng hoặc đối soát kéo dài có thể làm khoảng cách lớn hơn.

Hàng đợi RAM chứa tối đa 1.000 bản ghi, dành một chỗ cho số đo. Khi đầy, NC4 vẫn cho thay thế bản ghi chưa gửi cùng loại. Bản ghi mới bị từ chối sẽ tăng bộ đếm tương ứng và báo `QUEUE_FULL`.

## Thời gian và đối soát

- Chỉ chạy một luồng ghi cho kênh. NC4 kiểm tra tên 5 field và đọc mốc cuối của kênh trước khi ghi.
- NC4 cấp `created_at` khi gửi lần đầu, theo giây nhận dữ liệu hoặc giây ngay sau bản ghi trước nếu trùng hay đảo thứ tự. Nếu mốc này nằm trong tương lai, NC4 chờ. NC5 vẽ theo `created_at`, có thể lệch giờ nhận khi xếp hàng.
- `status` lưu giờ nhận gốc trong `receivedAt`. Số đo giữ `source: "mqtt"`, `kind: "measurement"`, `seq` và `measuredAtMs` nếu có để NC8 lọc lịch sử.
- Từ lần POST đầu, bản ghi giữ nguyên ở đầu hàng đợi. Nếu phản hồi là `0` hoặc không rõ kết quả, NC4 đọc lại theo `created_at` và so khớp `status` trước khi thử lại. Nếu trùng giờ với bản ghi khác, NC4 tạm dừng để kiểm tra.

## Kiểm thử và triển khai

1. Từ thư mục gốc, chạy `node node-red/test/nc4-queue.test.cjs` để thử bằng đồng hồ và HTTP giả lập, không dùng khóa thật.
2. Đồng bộ cùng Function `nc4-queue` (ID `9e2ed6beba3dacba`) trong `node-red/exports/kiet-flows.json` và `node-red/flows.json`. Launcher chỉ chép flow khi chưa có `node-red/.runtime/flows.json`. Với runtime có sẵn, cập nhật phần On Message của Function hiện hữu trong Editor để tránh tạo thêm luồng ghi.
3. **Deploy lại Function hoặc khởi động lại sẽ xóa hàng đợi RAM.** Nếu cần giữ dữ liệu cũ, ngừng cấp thêm bản tin và chờ hàng đợi hết, kể cả request đang xử lý hoặc cần đối soát, trước khi Deploy.
4. Khi thử trên mạch, theo dõi `nc4-queue` và `thingspeak-queue-status`. Cho tín hiệu mưa dao động trong khi DHT vẫn gửi đều. Đối chiếu các lượt ghi Field 1/2 xen giữa sự kiện, biểu đồ NC5 và lịch sử NC8. Che khóa API khi ghi hình.
