# Đồng hồ vạn năng (DMM): module cắm sẵn và đấu nối

Trạng thái firmware:
| Chức năng | Phần cứng | Firmware |
| :--- | :--- | :--- |
| Điện áp DC 0–60 V | ADS1115 + phân áp 1:20 (ESP32-C5, I2C) | **Đã có**, hiện trên trang Multimeter |
| Dòng DC 0–16 A, công suất | INA226 + shunt 5 mΩ (ESP32-C5, I2C) | Đọc được và gửi sang RP2350, **chưa hiện trên màn hình** |
| Thông mạch | Module LM393 → RP2350 GP27 | **Đã có** (chữ BEEP/OPEN), chưa kêu còi |
| Điện áp AC | ZMPT101B → RP2350 GP26 | **Chưa có** |
| Điện trở, tụ, diode | — | **Chưa có** (chưa thiết kế mạch) |

---

## 1. Đấu nối

Tất cả module dùng chân cắm 2.54 mm, nối bằng dây DuPont.

| Module | Chân module | Nối tới | Ghi chú |
| :--- | :--- | :--- | :--- |
| **ADS1115** (0x48) | VDD, GND | 3.3 V, GND của ESP32-C5 | **Cấp 3.3 V**, không cấp 5 V |
| | SDA / SCL | ESP32 **IO0 / IO1** | |
| | ADDR | GND | Địa chỉ 0x48 |
| | A0 | Điểm giữa cầu phân áp | |
| Cầu phân áp 1:20 | 190 kΩ (que đỏ → A0), 10 kΩ (A0 → GND) | | 60 V vào → 3.0 V ra. Dùng trở 1 %. Thêm diode kẹp/TVS ở A0 nếu có thể cắm nhầm áp cao |
| **INA226** (0x40) | VCC, GND | 3.3 V, GND | |
| | SDA / SCL | ESP32 **IO0 / IO1** | Chung bus với ADS1115 |
| | IN+ / IN− | Nối tiếp với tải | Shunt **5 mΩ** (`DMM_SHUNT_OHM`). Tối đa ~16 A (81.9 mV / 5 mΩ). Module đã gắn shunt 0.1 Ω thì chỉ đo tới 0.8 A: sửa `DMM_SHUNT_OHM` cho khớp |
| | VBUS | Phía nguồn của tải | Để đo công suất. **Tối đa 36 V** |
| **SHT31** (0x44) | VIN, GND, SDA, SCL | 3.3 V, GND, IO0, IO1 | Nhiệt độ/độ ẩm phòng, hiện ở Dashboard |
| **LM393** thông mạch | VCC, GND | **3.3 V** của Pico 2, GND | Cấp 3.3 V để DO không vượt quá 3.3 V |
| | DO | RP2350 **GP27** | LOW = thông mạch |
| **ZMPT101B** | VCC, GND, OUT | 3.3 V, GND, RP2350 **GP26** | Cấp 3.3 V (hoặc 5 V + phân áp ở OUT). GP26 không chịu 5 V. Firmware chưa có |

Hệ số phân áp nằm ở `ESP32_C5_Net/src/sensors/i2c_sensors.h` (`DMM_DC_DIVIDER = 20`). Đổi trở thì sửa số này.

---

## 2. Cảnh báo an toàn
- Que đo DC **không cách ly** với mạch: GND que đen chính là GND của trạm. Không đo mạch có mass nổi so với trạm (ví dụ nguồn không cách ly từ lưới điện).
- ZMPT101B có biến áp cách ly, nhưng phía 220 V vẫn nguy hiểm: dùng cầu chì, cọc đo có vỏ cách điện, không chạm khi đang cắm điện.
