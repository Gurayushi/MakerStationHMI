# MakerStation HMI: Quy trình vận hành

Tài liệu mô tả **những gì firmware hiện tại làm được**. Phần chưa có được ghi rõ ở cuối mỗi chương.

Số trang DWIN (theo `RP2350_Core/src/ui/dwin_hmi.h`): 0 Dashboard, 1 Oscilloscope, 2 Multimeter, 3 Goot Solder, 4 Signal Gen, 5 Macro Deck, 6 Device Manager, 7 Task Manager, 8 SSH Terminal.

---

## 1. Khởi động

1. Cấp nguồn 24 V. Màn hình DWIN hiện trang 0.
2. RP2350 hỏi ESP32-C5 qua SPI mỗi 50 ms. Nếu hơn 1 s không nhận được khung hợp lệ, các ô số của trạm hàn về 0 và ô DMM hiện `NO LINK ESP32`.
3. Trạm hàn khởi động ở trạng thái **TẮT**.
4. ESP32-C5 tự kết nối Wi-Fi đã lưu (tối đa 10 mạng, lưu khi kết nối thành công) và quét lại mỗi 10 s khi mất mạng. Không bật SoftAP.

Chưa có: trang cài Wi-Fi và bàn phím ảo trên DWIN. Lệnh `WIFI_SCAN` / `WIFI_CONNECT` đã có trong giao thức SPI và phía ESP32, nhưng giao diện chưa có nút gọi.

---

## 2. Trạm hàn Goot (trang 3 + núm vặn EC11)

| Thao tác | Kết quả |
| :--- | :--- |
| Nhấn núm EC11 | Bật / tắt heater. Bật lại cũng xóa lỗi đã chốt |
| Xoay núm | ±5 °C mỗi nấc (100–450 °C) |
| Giữ núm 0.6 s | Boost +50 °C trong 30 s (tối đa 450 °C), rồi về nhiệt độ đã đặt |
| Chạm preset 250 / 300 / 350 / 400 | Đặt nhiệt độ **và bật heater** |
| Chạm BOOST | Boost (chỉ khi đang gia nhiệt) |
| Để yên tay hàn 3 phút | Standby 200 °C |
| Để yên 10 phút | Sleep (tắt heater) |
| Cầm tay hàn lên | Về đúng nhiệt độ đã đặt |

Màn hình hiển thị: nhiệt độ thực (VP 0x0300), nhiệt độ đặt (0x0302), % công suất (0x0310).

Khi gặp lỗi (cảm biến hỏng, quá 480 °C, cấp nhiệt mà nhiệt không lên), heater tắt và **giữ tắt** cho tới khi nhấn núm bật lại. Xem [soldering_hardware_guide.md](ESP32_C5_Net/src/soldering/soldering_hardware_guide.md).

Chưa có: hiển thị chữ trạng thái (STANDBY / SLEEP / LỖI) trên màn hình, nút HEAT ON/OFF trên màn hình, đồ thị nhiệt độ (0x0320). Trạng thái đã có trong telemetry (`solder_state`).

---

## 3. Đồng hồ vạn năng (trang 2)

| Nút | Hiển thị |
| :--- | :--- |
| V DC | Điện áp DC 0–60 V từ ADS1115 (2 chữ số thập phân). Không thấy ADS1115 thì hiện `V DC: no ADS1115` |
| CONT | `CONT: BEEP` khi module LM393 báo thông mạch, `CONT: OPEN` khi hở |
| V AC, OHM | `chua co` |

Chưa có: V AC (ZMPT101B), điện trở, tụ, diode, còi thông mạch, hiển thị dòng/công suất INA226 (đã đo và gửi sang RP2350), HOLD.

---

## 4. Dashboard (trang 0)

- Ô nhiệt độ (VP 0x0020) hiện **nhiệt độ phòng từ SHT31** nếu có cảm biến.
- VP 0x0714 hiện nhiệt độ chip RP2350.

Chưa có: giờ NTP, thời tiết, AQI.

---

## 5. Chưa triển khai

| Khối | Ghi chú |
| :--- | :--- |
| Máy hiện sóng (trang 1) | Chỉ có kế hoạch chân: [scope_hardware_guide.md](RP2350_Core/src/scope/scope_hardware_guide.md). Nút RUN/STOP, AUTO bị bỏ qua |
| Máy phát sóng (trang 4) | Bus DAC GP6–GP13 dành sẵn |
| Macro Deck / USB HID (trang 5) | |
| Device Manager (trang 6) | |
| Task Manager qua SSH (trang 7) | ESP32 chưa có SSH client. Nút KILL / RESTART bị bỏ qua có chủ đích: giao diện chưa có chỗ chọn tiến trình, gửi lệnh lúc này có thể kill nhầm |
| SSH Terminal (trang 8) | |
| Điều khiển hồng ngoại | ESP32 đã có học lệnh và phát lại bằng RMT (`esp32_ir_rmt.cpp`), chưa có giao diện và chưa lưu NVS |
| Web dashboard, OTA | |

---

## 6. Nạp firmware

| Phần | Cách nạp |
| :--- | :--- |
| RP2350 | Giữ nút BOOTSEL, cắm USB → `cd RP2350_Core && pio run -t upload` (hoặc chép file `.uf2` trong `.pio/build/rp2350/` vào ổ RP2350) |
| ESP32-C5 | Cắm USB của DevKit → `cd ESP32_C5_Net && pio run -t upload` |
| Màn hình DWIN | Chép thư mục `DWIN_SET` vào thẻ microSD FAT32, cắm vào màn hình, cấp nguồn, chờ nạp xong rồi rút thẻ |

Khi nạp ESP32-C5, heater được trở 10 kΩ giữ tắt. Không giữ núm EC11 (IO28 = nút BOOT) khi cắm điện, trừ khi muốn vào chế độ nạp.

Test logic trên PC (không cần board): xem đầu file [tests/test_host.cpp](tests/test_host.cpp).
