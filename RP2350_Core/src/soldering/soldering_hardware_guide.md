# Sơ Đồ Nguyên Lý & Hướng Dẫn Kỹ Thuật: Trạm Hàn Mũi Goot RX-80HRT (PID Controller)

Tài liệu này cung cấp sơ đồ nguyên lý mạch công suất, mạch khuếch đại can nhiệt và hướng dẫn đấu nối chân chi tiết cho **Khối Trạm Hàn Thông Minh Mũi Goot RX-80HRT (hoặc T12)** điều khiển bằng thuật toán PID thời gian thực trên vi điều khiển **Raspberry Pi RP2350 (Core 1)**.

---

## 1. Sơ Đồ Khối Nguyên Lý Mạch Trạm Hàn Goot (Soldering Hardware Architecture)

```text
[Nguồn 24V DC / 4A-5A] ──────────────────────────┬──► [Chân 1: Dương Mũi Hàn (+)]
                                                  │
[GPIO 28 (PWM 50Hz)] ──► [Transistor 2N3904] ──► [N-MOSFET AOD4184] ──► [Chân 2: Âm Mũi Hàn (-)]
                              (Lái Gate)              │ (Đóng ngắt GND)
                                                      │
                                                      ▼
[Chân 3: Can Nhiệt (mV)] ──► [Lọc RC 1k + 0.1uF] ──► [Op-Amp LMV358] ──► [GPIO 27: ADC1 RP2350]
                                                     (Khuếch đại x150)        (Đọc nhiệt độ 0-3V)

[Chân 4: Cảm Biến Rung SW-18020P] ────────────────────────────────────► [GPIO 22: RP2350 (Sleep)]
[Chân 5: Vỏ Kim Loại Mũi Hàn] ────────────────────────────────────────► [Nối Mass Vỏ ESD Ground]
```

---

## 2. Bảng Đấu Nối Giắc Cắm Hàng Không GX12 (5 Chân) Ra Tay Hàn Goot

Chuẩn giắc cắm kim loại tròn **GX12 5-Pin** được phân bổ chân như sau:

| Số Chân Trên GX12 | Tên Tín Hiệu | Màu Dây Tay Hàn | Đấu Nối Vào Mạch Trên Bo RP2350 | Ghi Chú An Toàn |
| :---: | :--- | :--- | :--- | :--- |
| **Pin 1** | `HEATER_PLUS (+)` | Dây Đỏ (Dày) | Nối vào cực dương nguồn **`+24V DC`** | Chịu dòng đốt 4A liên tục |
| **Pin 2** | `HEATER_MINUS (-)`| Dây Xanh/Đen (Dày)| Nối vào chân Drain (D) của **`MOSFET AOD4184`** | Đóng ngắt mass điều khiển nhiệt |
| **Pin 3** | `TC_SENSE (mV)`   | Dây Trắng/Vàng | Nối vào chân ngõ vào ngắt lọc của **`Op-Amp LMV358`** | Đọc tín hiệu can nhiệt 0 - 15 mV |
| **Pin 4** | `VIBRATION_SW`    | Dây Xanh lá mạ | Nối vào chân **`GPIO 22`** (kéo trở 10k lên 3.3V) | Cảm biến rung nhận diện gác tay |
| **Pin 5** | `ESD_GROUND`      | Dây Vỏ bọc kim | Nối vào **`GND Mass Nguồn Hệ Thống`** | Chống tĩnh điện bảo vệ chip CMOS |

---

## 3. Bảng Danh Mục Linh Kiện Cần Chuẩn Bị (Định Dạng Sạch)

| Tên Linh Kiện | Mã Linh Kiện Thực Tế | Kiểu Chân Cắm | Mức Giá Tham Khảo | Vai Trò Kỹ Thuật |
| :--- | :--- | :---: | :---: | :--- |
| **1. Khóa Công Suất 24V** | **N-MOSFET AOD4184A** (hoặc IRLR7843) | TO-252 (hoặc TO-220 cắm) | **7.000 đ** | Đóng ngắt 24V / 50A, nội trở 4.5 mΩ không nóng. |
| **2. Kích Mở Cổng Gate** | 1 Transistor **2N3904** + 2 Điện trở 1kΩ, 10kΩ | Chân cắm cắm lỗ TO-92 | **2.000 đ** | Kích mở dứt khoát cổng MOSFET ở điện áp 12V-24V. |
| **3. Khuếch Đại Can Nhiệt**| 1 IC Op-Amp **LMV358** (hoặc AD8551, INA180) | Chân cắm DIP-8 | **5.000 đ** | Khuếch đại vi sai x150 lần tín hiệu 0-15mV lên 0-3.0V. |
| **4. Lọc Nhiễu Xung Cắt** | 1 Tụ gốm 0.1 uF (104) + 1 Điện trở 1 kΩ | Chân cắm cắm lỗ | **500 đ** | Bộ lọc thông thấp RC dập tắt hoàn toàn xung cảm ứng. |
| **5. Cảm Biến Nhận Diện Gác**| 1 Cảm biến rung bi lăn **SW-18020P** | Chân cắm cắm lỗ | **3.000 đ** | Tự động hạ nhiệt về 150°C sau 3 phút gác tay hàn. |
| **6. Giắc Cắm Vỏ Máy** | 1 Bộ giắc cắm kim loại **GX12 5-Pin** (đực + cái) | Bắt ốc ren vặn | **18.000 đ** | Giắc cắm hàng không tiếp xúc dòng lớn và rất bền. |
| **7. Tay & Mũi Hàn** | Mũi **Goot RX-80HRT-B** + Vỏ tay hàn silicon | Chuẩn Goot / T12 | **120.000 đ - 180.000 đ** | Đầu mũi hàn cao cấp đạt 350°C chỉ sau 6 giây. |
| **8. Nguồn Nuôi Toàn Trạm** | Adapter **24V DC (4A - 5A / 100W)** | Giắc tròn 5.5x2.5mm | **80.000 đ - 120.000 đ** | Cấp nguồn nuôi trạm hàn và toàn bộ hệ thống. |

---

## 4. Chu Kỳ Vận Hành Đốt Nhiệt & Đo Lường (Timing Flow)

Để đảm bảo nguồn 24V không bao giờ xông vào làm hỏng Op-Amp đo nhiệt độ, RP2350 Core 1 thực thi chu kỳ thời gian thực 50 Hz chuẩn:

```text
[0 ms] ──────────────────────────────────────────────────────────► [45 ms] ──► [50 ms]
├──────────────────────────────────────────────────────────────────┤         ├──┤
│                 BẬT XUNG PWM (GIA NHIỆT 24V)                     │ TẮT PWM │ĐO│
│            Đốt nóng mũi hàn theo tỷ lệ phần trăm công suất       │ (5 ms)  │mV│
└──────────────────────────────────────────────────────────────────┴─────────┴──┘
```

1. **Khâu 1: Gia nhiệt (0 đến 45 mili-giây):**
   - Core 1 phát xung PWM mở MOSFET cấp dòng điện 24V nung nóng ruột nhiệt của mũi Goot.
2. **Khâu 2: Ngắt an toàn (45 đến 47 mili-giây):**
   - Core 1 tắt hoàn toàn MOSFET, chờ 2 mili-giây để điện áp cảm ứng tiêu tán sạch về 0V.
3. **Khâu 3: Đo nhiệt độ sạch (47 đến 50 mili-giây):**
   - Chân `ADC1 (GPIO 27)` đọc giá trị điện áp can nhiệt sau khi đã khuếch đại qua Op-Amp.
   - Thuật toán PID tính toán sai lệch giữa nhiệt độ thực tế và nhiệt độ cài đặt $\rightarrow$ cập nhật lại chu kỳ mở PWM cho chu kỳ tiếp theo.
