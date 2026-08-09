# Hướng Dẫn Kỹ Thuật & Sơ Đồ Cắm Dây: Full Digital Multimeter (Zero-Soldering Plug & Play)

Tài liệu này cung cấp sơ đồ cắm dây chi tiết (Pin-to-Pin Wiring Guide) và cấu hình trọn bộ **Module làm sẵn 100% không cần hàn (Plug & Play Modules)** cho khối **Đồng Hồ Vạn Năng Số (Digital Multimeter - DMM)** chuyên nghiệp trên bo mạch **MakerStation HMI**, bao gồm:
- Đo Điện Áp DC dải rộng (0V – 60V).
- Đo Điện Áp Xoay Chiều AC True-RMS cách ly chống giật (0V – 250V AC, đo trực tiếp ổ điện 220V).
- Đo Dòng Điện DC/AC & Công Suất (0A – 10A / 20A qua điện trở Shunt hợp kim).
- Đo Điện Trở (1 mΩ – 60 MΩ) & Đo Tụ Điện (1 pF – 100.000 uF).
- Bíp Thông Mạch Tức Thì (< 0.5 ms) & Đo Diode/LED.

---

## 1. Sơ Đồ Khối Ghép Nối Trọn Bộ Module Làm Sẵn (Zero-Soldering Architecture)

```text
                                                ┌──────────────────────────────────────┐
                                                │   BỘ ĐO LƯỜNG CHÍNH (MAIN CORE)      │
                                                │         Module ADC 16-Bit ADS1115    │
                                                │       (I2C: SCL=GPIO 5, SDA=GPIO 4)  │
                                                └──────────────────┬───────────────────┘
                                                                   │
       ┌───────────────────────────┬───────────────────────────────┼───────────────────────────┐
       ▼                           ▼                               ▼                           ▼
[Kênh A0: Đo V DC (0-60V)]   [Kênh A1: Đo V AC (220V)]   [Kênh A2: Đo Ohm & Tụ]      [Kênh A3: Đo Diode/LED]
       │                           │                               │                           │
[Module Voltage Sensor DC]  [Module Cách Ly ZMPT101B]   [Nguồn Dòng Chuẩn 4 Nấc]    [Nguồn Dòng Thắp Sáng LED]
(Hạ áp 60V -> 2.5V)         (Biến áp hạ 220V -> 2.5V)   (Đo từ 1mΩ đến 60MΩ)        (Hở mạch 5.0V đo LED 3.2V)
       │                           │                               │                           │
       ▼                           ▼                               ▼                           ▼
[Que Đo ĐỎ / ĐEN (DC)]      [Que Đo Cắm Ổ Điện AC]      [Que Đo Kẹp Linh Kiện]      [Que Đo Kẹp Chân Diode]

──────────────────────────────────────────────────────────────────────────────────────────────────────────
[Module Đo Dòng Tải INA226] ──(I2C Chung: GPIO 4, 5)──► Đo Dòng Lớn 0 - 10A/20A & Công Suất W / mAh / Wh
[Module Còi Bíp Nhanh LM393] ──(Nối Chân GPIO 29)──────► Bíp Thông Mạch Siêu Tốc < 0.5ms (Không Độ Trễ)
```

---

## 2. Bảng Danh Mục Các Module Làm Sẵn & Hướng Dẫn Cắm Dây Chi Tiết

Tất cả các module dưới đây đều có sẵn chân cắm chuẩn **2.54mm**, bạn chỉ cần dùng **dây cắm 2 đầu cái-cái (DuPont Wires)** để cắm nối mà không cần cầm mỏ hàn:

| Tên Module Cần Mua | Giá Tham Khảo | Chân Trên Module | Cắm Sang Chân Vi Điều Khiển RP2350 | Vai Trò Chức Năng |
| :--- | :---: | :--- | :--- | :--- |
| **1. Module ADC 16-Bit ADS1115**<br>(Trái tim đo lường của DMM) | **`28.000 đ`** | `VDD`<br>`GND`<br>`SCL`<br>`SDA`<br>`ADDR` | Cấp nguồn **`3.3V`** RP2350<br>Cấp mass **`GND`** RP2350<br>**`GPIO 5`** (I2C0 SCL)<br>**`GPIO 4`** (I2C0 SDA)<br>Nối xuống **`GND`** (Địa chỉ 0x48) | Bộ chuyển đổi 16-bit 65.536 mức, tích hợp nguồn chuẩn tham chiếu chống trôi nhiệt. |
| **2. Module Phân Áp DC (Voltage Sensor)**<br>(Đo điện áp 0V - 60V DC) | **`4.000 đ`** | `VCC / GND (Ốc Domino)`<br>`S (Tín hiệu ra)`<br>`- (Mass)` | Nối 2 Cọc cắm que đo DC<br>Cắm vào chân **`A0`** của ADS1115<br>Cắm vào **`GND`** hệ thống | Phân áp chia 1:10 nén an toàn mức 60V về dưới 2.5V đưa vào chip ADS1115. |
| **3. Module Cách Ly AC ZMPT101B**<br>(Đo an toàn ổ điện xoay chiều 220V) | **`32.000 đ`** | `Ốc AC In (L/N)`<br>`VCC / GND`<br>`OUT (Tín hiệu ra)` | Nối 2 Cọc cắm que đo AC 220V<br>Cấp nguồn **`5V`** & **`GND`**<br>Cắm vào chân **`A1`** của ADS1115 | Biến áp cách ly chống giật 100%, nắn sóng 220V AC thành sóng 2.5V an toàn. |
| **4. Module Đo Dòng & Công Suất INA226**<br>(Đo dòng tải 0A - 10A / 20A) | **`30.000 đ`** | `VBUS / GND`<br>`SCL / SDA`<br>`IN+ / IN- (Cọc ốc to)` | Cấp nguồn **`3.3V`** & **`GND`**<br>Nối chung vào **`GPIO 5 & 4`**<br>Mắc nối tiếp với tải cần đo | Hàn sẵn điện trở Shunt manganin 0.1%, đo dòng A, công suất W, dung lượng mAh. |
| **5. Module So Sánh Bíp LM393 + Còi**<br>(Bíp thông mạch không độ trễ) | **`8.000 đ`** | `VCC / GND`<br>`IN+ / IN-`<br>`DO (Ngõ ra còi)` | Cấp nguồn **`5V`** & **`GND`**<br>Nối song song 2 que đo<br>Cắm vào chân **`GPIO 29`** (Kích còi) | IC LM393 lật trạng thái tức thì < 0.5 ms khi điện trở que đo chập < 30 Ohm. |

- **Tổng chi phí trọn bộ 5 module đo lường Full tính năng:** Chỉ khoảng **`102.000 VNĐ`** (rất rẻ, an toàn tuyệt đối và đạt chuẩn máy đo chuyên nghiệp).

---

## 3. Thuật Toán Xử Lý & Hiệu Năng Đo Lường Đạt Được

1. **Đo Điện Áp AC True-RMS (Điện Lưới 220V):**
   - RP2350 lấy 200 mẫu trong 1 chu kỳ sóng 50 Hz (chu kỳ 20 ms).
   - Tự động trừ mức điện áp dịch tâm DC Offset (2.5V) và tính toán căn bậc hai trung bình bình phương $V_{rms} = \sqrt{\frac{1}{N}\sum (V_i - 2.5)^2} \times K_{calib}$.
   - Cho kết quả điện áp hiệu dụng thực chuẩn xác cả khi điện lưới bị méo hài hoặc dùng biến tần.

2. **Đo Tụ Điện Bằng Phần Cứng RP2350:**
   - Sử dụng bộ đếm thời gian Timer nano-giây trên chân `GPIO 26`.
   - Bơm điện áp nạp tụ qua điện trở chuẩn $10\text{ k}\Omega$ và đo thời gian đạt ngưỡng $63.2\%$ ($1\tau$) $\rightarrow$ Tính ra dung lượng từ $1\text{ pF}$ đến $100.000\ \mu\text{F}$ trong vòng $0.1$ giây.

3. **Chức Năng Tự Giữ Số Đo Thông Minh (Auto-Hold):**
   - Khi que đo tiếp xúc ổn định trong 1.0 giây (độ dao động $< 0.1\%$) $\rightarrow$ Màn hình DWIN tự động phát tiếng bíp ngắn và đóng băng con số đo được trên màn hình, giúp bạn rút que đo ra để đọc số một cách thảnh thơi.
