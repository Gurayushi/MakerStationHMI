# Sơ Đồ Nguyên Lý & Hướng Dẫn Đấu Nối Phần Cứng: Dual Oscilloscope 100 MSPS

Tài liệu này cung cấp sơ đồ nối dây chi tiết từng chân (Pin-to-Pin Wiring Guide), bảng linh kiện thực tế và nguyên lý mạch tiền khuếch đại tương tự (**Analog Front-End - AFE**) cho khối **Máy hiện sóng 2 kênh 100 MSPS** trên nền tảng vi điều khiển **Raspberry Pi RP2350** và chip ADC **AD9288**.

---

## 1. Bảng Đấu Nối Chân Chi Tiết Giữa Chip ADC AD9288 & RP2350

Chip **AD9288BSTZ-100** là IC lấy mẫu ADC kép 8-bit (Dual Channel 8-bit ADC, 100 MSPS, đóng gói chân LQFP-48). Các chân được nối thẳng vào header mở rộng của RP2350 như sau:

| Chân trên AD9288 | Tên Chân (Pin Name) | Chức Năng Tín Hiệu | Nối vào Chân RP2350 (GPIO) | Ghi Chú Kỹ Thuật |
| :---: | :--- | :--- | :---: | :--- |
| **Pin 14** | `CLKA` | Xung Clock lấy mẫu Kênh 1 | **`GPIO 24`** | Xung vuông 100MHz từ PWM/PLL RP2350 |
| **Pin 35** | `CLKB` | Xung Clock lấy mẫu Kênh 2 | **`GPIO 24`** | Nối chung với CLKA để lấy mẫu đồng thời |
| **Pin 1**  | `INA+` | Ngõ vào tín hiệu tương tự Ch1 | Ngõ ra từ Op-Amp AFE Ch1 | Dải điện áp vi sai $0.5\text{V} - 1.5\text{V}$ |
| **Pin 2**  | `INA-` | Ngõ vào đảo Kênh 1 | Nối tụ $0.1\ \mu\text{F}$ xuống GND | Cố định điểm tham chiếu DC |
| **Pin 47** | `INB+` | Ngõ vào tín hiệu tương tự Ch2 | Ngõ ra từ Op-Amp AFE Ch2 | Dải điện áp vi sai $0.5\text{V} - 1.5\text{V}$ |
| **Pin 48** | `INB-` | Ngõ vào đảo Kênh 2 | Nối tụ $0.1\ \mu\text{F}$ xuống GND | Cố định điểm tham chiếu DC |
| **Pin 16** | `D0A` (Bit 0 LSB) | Dữ liệu bit 0 Kênh A | **`GPIO 16`** | Khối PIO0 đọc song song 8-bit |
| **Pin 17** | `D1A` (Bit 1) | Dữ liệu bit 1 Kênh A | **`GPIO 17`** | Bus dữ liệu song song |
| **Pin 18** | `D2A` (Bit 2) | Dữ liệu bit 2 Kênh A | **`GPIO 18`** | Bus dữ liệu song song |
| **Pin 19** | `D3A` (Bit 3) | Dữ liệu bit 3 Kênh A | **`GPIO 19`** | Bus dữ liệu song song |
| **Pin 20** | `D4A` (Bit 4) | Dữ liệu bit 4 Kênh A | **`GPIO 20`** | Bus dữ liệu song song |
| **Pin 21** | `D5A` (Bit 5) | Dữ liệu bit 5 Kênh A | **`GPIO 21`** | Bus dữ liệu song song |
| **Pin 22** | `D6A` (Bit 6) | Dữ liệu bit 6 Kênh A | **`GPIO 22`** | Bus dữ liệu song song |
| **Pin 23** | `D7A` (Bit 7 MSB) | Dữ liệu bit 7 Kênh A | **`GPIO 23`** | Bit có trọng số cao nhất |
| **Pin 25** | `OEB` | Output Enable (Bật ngõ ra) | **GND** | Kéo xuống mass để luôn xuất dữ liệu |
| **Pin 26** | `PWDN` | Power Down (Chế độ ngủ) | **GND** | Kéo xuống mass để chip luôn hoạt động |
| **Pin 12, 37**| `VDD` | Nguồn cấp Digital/Analog | **`+3.0V / +3.3V`** | Lọc qua cuộn cảm Ferrite Bead + tụ 10uF |
| **Pin 13, 36**| `GND` | Chân Mass đất chung | **GND Toàn Hệ Thống** | Nối vào mặt phẳng tiếp địa Ground Plane |

---

## 2. Sơ Đồ Nguyên Lý Mạch Tiền Khuếch Đại Ngõ Vào (Analog Front-End - AFE)

Mỗi kênh đo (Ch1 và Ch2) sẽ có 1 mạch tiền khuếch đại AFE độc lập hoàn toàn giống nhau:

```text
                                              +3.3V
                                                │
                                            [Diode BAT54S]
                                                ▲
[Giắc BNC Que Đo]                               │
   ○──[Khóa AC/DC]──[Cầu Phân Áp 1X/20X]──┬──[Op-Amp Buffer]──► [Chân INA+ (AD9288)]
   │      (Tụ C)      (R1=900k, R2=100k)   │    (OPA656 / AD8066)
   │                                      ▼
  GND                               [Diode BAT54S]
                                          │
                                         GND (0V)
```

### Chi Tiết Từng Khâu Trong Mạch AFE:
1. **Khâu Chọn Ghép Tín Hiệu AC / DC Coupling:**
   - Sử dụng 1 công tắc trượt gạt cơ khí hoặc rơ-le tín hiệu nhỏ:
     - Gạt sang **`DC`**: Tín hiệu từ que đo đi thẳng vào mạch phân áp (đo cả điện áp một chiều và xoay chiều).
     - Gạt sang **`AC`**: Tín hiệu đi qua tụ gốm **`0.1 μF (100V)`** để chặn hoàn toàn thành phần một chiều DC, chỉ cho sóng dao động đi qua (rất hữu ích khi soi sóng nhiễu Ripple trên đường nguồn 5V/12V/24V).
2. **Khâu Phân Áp Chọn Thang Đo (Voltage Attenuator):**
   - Mạch cầu chia điện trở chính xác cao $0.1\%$:
     - Điện trở trên $R_1 = \mathbf{900\text{ k}\Omega}$ (chịu áp).
     - Điện trở dưới $R_2 = \mathbf{100\text{ k}\Omega}$ (nối mass GND).
     - Tỉ lệ phân áp: $\frac{100k}{900k + 100k} = \mathbf{1:10}$. Khi đo điện áp lớn $60\text{V}$, điện áp sau khi chia áp chỉ còn $6.0\text{V}$.
3. **Tầng Kẹp Áp Bảo Vệ Tuyệt Đối (Clamping Protection):**
   - Sử dụng cặp Diode kép siêu nhanh **`BAT54S`** (thời gian đáp ứng $< 5\text{ ns}$):
     - Diode 1 kẹp lên đường nguồn $+3.3\text{V}$: Ngăn không cho điện áp vượt quá $3.6\text{V}$.
     - Diode 2 kẹp xuống đường mass $0\text{V}$: Ngăn điện áp âm $<-0.3\text{V}$.
     - Nhờ đó, dù bạn có vô tình cắm nhầm điện thế cao thì chip ADC và vi điều khiển vẫn an toàn 100%.
4. **Tầng Đệm Trở Kháng Cao (JFET Op-Amp Buffer):**
   - Sử dụng IC Op-Amp tốc độ cao **`OPA656`** hoặc **`AD8066`** (Dual Op-Amp băng thông 145 MHz):
     - Đạt chuẩn trở kháng ngõ vào máy hiện sóng quốc tế: **$1\text{ M}\Omega \parallel 15\text{ pF}$**.
     - Khử hoàn toàn hiện tượng sụt áp trên mạch được đo khi kẹp que đo vào.
     - Chuyển đổi tín hiệu thành dải $0.5\text{V} - 1.5\text{V}$ sạch nhiễu cấp thẳng vào chân `INA+` của AD9288.

---

## 3. Danh Mục Linh Kiện Cần Chuẩn Bị Cho Mạch Oscilloscope

| Tên Linh Kiện | Mã Linh Kiện Thực Tế | Số Lượng | Chức Năng Trong Mạch |
| :--- | :--- | :---: | :--- |
| **Chip ADC 100MSPS** | `AD9288BSTZ-100` | 1 | Lấy mẫu sóng siêu tốc 100 triệu lần/giây |
| **Op-Amp Tốc Độ Cao** | `AD8066ARZ` (hoặc `OPA656`) | 1 | Bộ đệm tiền khuếch đại AFE băng thông rộng |
| **Diode Kẹp Bảo Vệ** | `BAT54S` (SOT-23) | 2 | Dập xung quá áp bảo vệ an toàn ngõ vào |
| **Điện Trở Chuẩn 0.1%** | $900\text{ k}\Omega, 100\text{ k}\Omega, 1\text{ M}\Omega, 50\ \Omega$ | 10 | Phân áp chia thang đo chính xác cao |
| **Tụ Lọc Nhiễu Cao Tần** | $0.1\ \mu\text{F}$ (104) và $10\ \mu\text{F}$ | 10 | Lọc phẳng đường nguồn VDD của ADC |
| **Giắc Cắm BNC** | BNC Female PCB Mount (chân đồng) | 2 | Cổng cắm que đo chuẩn công nghiệp |
| **Cặp Que Đo Sóng** | `P6100` (100 MHz, có gạt 1X/10X) | 1 bộ | Que đo máy hiện sóng có kẹp mass cá sấu |
