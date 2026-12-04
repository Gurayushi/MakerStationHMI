# Trạm hàn Goot RX-80HRT: phần cứng và đấu nối (ESP32-C5 + MAX31855)

Trạm hàn chạy trên **ESP32-C5** (`goot_station.cpp`, `solder_logic.cpp`). RP2350 chỉ gửi lệnh từ màn hình và hiển thị nhiệt độ.

---

## 1. Kiểm tra mũi hàn TRƯỚC khi mua linh kiện

MAX31855 đo **trực tiếp** can nhiệt (thermocouple), không cần op-amp. Điều kiện: hai dây can nhiệt phải **cách điện** với hai dây heater.

Cách kiểm bằng đồng hồ vạn năng (thang Ohm, mũi hàn nguội, chưa nối gì):
1. Tìm 2 chân heater: điện trở khoảng 4–8 Ω.
2. Tìm 2 chân can nhiệt: điện trở vài Ω trở xuống.
3. Đo giữa một chân can nhiệt và một chân heater:
   - **Hở mạch (> 1 MΩ)**: can nhiệt cách ly → dùng MAX31855 theo tài liệu này.
   - **Thông mạch**: can nhiệt nối tiếp heater (kiểu mũi T12). Khi MOSFET tắt, dây can nhiệt lên tới 24 V và **sẽ phá MAX31855**. Trường hợp này phải dùng mạch khác (khóa phía dương + op-amp, đo trong lúc tắt heater); tài liệu này không áp dụng.

Cũng xác định **loại can nhiệt**: MAX31855 bản thường là **loại K**. Đo nhiệt mũi bằng nhiệt kế rời rồi hiệu chỉnh (mục 5). Nếu sai lệch không tuyến tính (sai nhiều hơn ở 400 °C so với 250 °C), mũi không phải loại K: cần MAX31855 đúng loại (J/T/N…).

---

## 2. Sơ đồ khối

```text
 +24 V ─────────────────────────────────┬──► Heater (+)
                                        │
 ESP32 IO23 ──► [Module MOSFET] ──────► Heater (−)      (khóa phía mass)
        │       IN       OUT−
       10k
        │
       GND

 Can nhiệt (+/−) ──► MAX31855 T+ / T−  ──► IO24 SCK, IO25 SO, IO26 CS   (VCC 3.3 V)
 Cảm biến rung SW-18020P ─────────────────► IO3 ── (chân kia) GND
 Vỏ tay hàn / vỏ kim loại mũi ────────────► GND (chống tĩnh điện)
```

---

## 3. Đấu nối

| Tín hiệu | Nối từ | Nối tới | Ghi chú |
| :--- | :--- | :--- | :--- |
| Heater + | Mũi hàn | +24 V | Dây ≥ 0.5 mm² |
| Heater − | Mũi hàn | OUT− của module MOSFET | |
| Điều khiển | ESP32 **IO23** | IN / PWM của module MOSFET | **10 kΩ từ IO23 xuống GND**: giữ heater tắt khi ESP32 reset, nạp code, treo |
| Can nhiệt + | Mũi hàn | MAX31855 **T+** | Đảo cực thì nhiệt độ đọc **giảm** khi đốt → firmware báo lỗi cảm biến |
| Can nhiệt − | Mũi hàn | MAX31855 **T−** | Không nối T− xuống GND |
| MAX31855 SCK | | ESP32 **IO24** | |
| MAX31855 SO (DO) | | ESP32 **IO25** | |
| MAX31855 CS | | ESP32 **IO26** | |
| MAX31855 VCC / GND | | 3.3 V / GND | |
| Cảm biến rung | SW-18020P | **IO3** và GND | Pull-up nội, không cần trở |

### Chọn module MOSFET
- Phải là loại **logic-level**, kích được bằng 3.3 V, và **không đảo** (IN mức cao = heater bật). Ví dụ: module "MOSFET trigger" dùng 2 con D4184 song song, hoặc tự làm với AOD4184 / IRLZ44N + gate driver.
- **Không** dùng mạch transistor kéo gate lên 24 V: Vgs tối đa của AOD4184 là 20 V, cấp 24 V vào gate sẽ hỏng MOSFET. Đây là lỗi trong tài liệu cũ.
- Dòng heater ~3–4 A ở 24 V: MOSFET Rds(on) thấp không cần tản nhiệt lớn.

---

## 4. Firmware làm gì

- Chu kỳ 250 ms: đọc MAX31855 khi heater đã tắt ≥ 110 ms (MAX31855 cần ~100 ms để chuyển đổi) → PID → bật heater tối đa **140 ms** → tắt.
- Công suất hiệu dụng tối đa ≈ 56 % công suất mũi. Nếu mũi cách ly tốt và số đọc không nhiễu khi đang đốt, có thể tăng `MAX_ON_MS` trong `goot_station.cpp`.
- **Heater luôn được tắt bằng timer phần cứng** (`esp_timer`), kể cả khi task điều khiển bị trễ. Nếu task treo hẳn, **watchdog reset ESP32**, chân IO23 về input và trở 10 kΩ kéo heater tắt.
- Tự ngắt và chốt lỗi khi:
  - MAX31855 báo lỗi (hở can nhiệt, chập GND/VCC) hoặc không trả lời → `ERROR_SENSOR`.
  - Nhiệt > 480 °C → `THERMAL_RUNAWAY`.
  - Cấp ~100 % trong 15 s, nhiệt còn thấp hơn target ≥ 50 °C mà tăng chưa tới 15 °C → `ERROR_SENSOR` (đứt heater, can nhiệt không ở trong mũi, đảo cực).
  - Lỗi chỉ xóa khi **bật lại heater** (nhấn núm vặn).
- Gác tay hàn 3 phút → 200 °C (standby); 10 phút → tắt (sleep). Cầm lên → về đúng nhiệt độ đã đặt.
- Boost: +50 °C trong 30 s (tối đa 450 °C).

Điều khiển:
| Thao tác | Kết quả |
| :--- | :--- |
| Xoay núm EC11 | ±5 °C mỗi nấc |
| Nhấn núm | Bật / tắt heater (xóa lỗi) |
| Giữ núm 0.6 s | Boost |
| Nút preset 250/300/350/400 trên màn hình | Đặt nhiệt độ và bật heater |
| Nút BOOST trên màn hình | Boost |

Bật nguồn thì heater **tắt**; phải nhấn núm hoặc chọn nhiệt độ mới đốt.

---

## 5. Hiệu chỉnh

1. Đặt 250 °C, chờ ổn định, đo mũi bằng nhiệt kế đầu dò mũi hàn (loại FG-100 hoặc tương đương). Ghi số thật `T1` và số màn hình `M1`.
2. Lặp lại ở 400 °C: `T2`, `M2`.
3. Trong `goot_station.h`:
   - `SOLDER_TC_GAIN = (T2 - T1) / (M2 - M1)`
   - `SOLDER_TC_OFFSET_C = T1 - M1 * SOLDER_TC_GAIN`
4. Hệ số PID (`solder_logic.h`: Kp 12.5, Ki 1.8, Kd 4.2) là giá trị khởi đầu, **chưa tune trên mũi thật**. Nếu vọt lố > 10 °C thì giảm Kp; nếu dao động chậm quanh target thì giảm Ki.

---

## 6. Hỏi đáp: dùng LMV358 (8 chân) thay MAX31855 được không?

Được về nguyên tắc, nhưng **không nên**:
- LMV358 có điện áp lệch (offset) tới ~7 mV. Can nhiệt loại K chỉ cho ~41 µV/°C, khuếch đại ×150 thì riêng offset đã gây sai **hàng trăm độ**, mỗi con một khác, trôi theo nhiệt độ phòng.
- Không có bù mối nối lạnh, không phát hiện đứt dây; phải tự làm phần cứng lọc, phân cực, hiệu chỉnh.

Nếu vẫn muốn dùng op-amp: chọn op-amp zero-drift (AD8551, OPA333, MCP6V01), nuôi 3.3 V, chân 4 (V−) nối GND, chân 8 (V+) nối 3.3 V, mạch khuếch đại không đảo ×100–150 với phân cực nhẹ ngõ vào để tránh kẹp ở 0 V, ngõ ra qua RC vào chân ADC, và phải hiệu chỉnh 2 điểm như mục 5.

**MAX31855 là lựa chọn cắm-là-chạy dễ nhất**: module bán sẵn có chân 2.54 mm, số đọc đã là °C (0.25 °C/bước), tự bù mối nối lạnh, tự báo hở/chập can nhiệt. Firmware hiện tại viết cho MAX31855.

---

## 7. Linh kiện

| Linh kiện | Ghi chú |
| :--- | :--- |
| Module **MAX31855** (loại K, hoặc đúng loại can nhiệt của mũi) | VCC 3.3 V |
| Module MOSFET logic-level không đảo (D4184 / AOD4184) | Kích được ở 3.3 V |
| Trở 10 kΩ | IO23 xuống GND |
| Cảm biến rung **SW-18020P** | Lắp trong tay hàn |
| Giắc GX12 7 chân (đực + cái) | 2 heater, 2 can nhiệt, 2 cảm biến rung, 1 vỏ (GND). Không dùng chung dây can nhiệt − làm GND |
| Nguồn 24 V ≥ 4 A | |
