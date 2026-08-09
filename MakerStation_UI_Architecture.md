# MakerStation HMI: Bản Đặc Tả Kiến Trúc Giao Diện DWIN DGUS (UI/UX Specification)

Tài liệu này quy chuẩn thiết kế giao diện cho màn hình màu công nghiệp **DWIN DGUS II 7.0" (1024x600 IPS)** với phong cách Dark-Mode Cyberpunk hiện đại, viền Neon phát sáng, loại bỏ hoàn toàn thanh sidebar cố định cồng kềnh và thay thế bằng **Bảng Ngăn Kéo Điều Hướng Thông Minh (Right-side Navigation Drawer)** trượt mượt mà từ cạnh phải màn hình.

---

## 1. Hệ Thống Màu Sắc Thiết Kế (Design Color Tokens)

| Thành Phần Giao Diện | Mã Màu Hex (RGB888) | Mã Màu DWIN (RGB565) | Phong Cách Hiển Thị |
| :--- | :---: | :---: | :--- |
| **Nền chính (Canvas Background)** | `#030307` | `0x0000` | Xám đen vũ trụ sâu thẳm, chống chói mắt khi làm việc ban đêm. |
| **Nền Card / Khối chức năng** | `#06060c` | `0x0021` | Kính mờ đục translucent, viền bo góc sắc sảo. |
| **Viền Neon Tĩnh (Normal Border)**| `#8b5cf6` | `0x8AEF` | Neon Violet ánh sáng dịu. |
| **Viền Glow / Điểm Nhấn Active** | `#bc39fa` | `0xBC1F` | Neon Magenta đậm nổi bật khi chạm cảm ứng / Cảnh báo tải nặng. |
| **Chữ số đo chính (Primary Text)** | `#f3f4f6` | `0xFFFF` | Trắng sáng tinh khiết, phản xạ và độ tương phản cao. |
| **Chữ phụ / Đơn vị đo (Secondary)**| `#a78bfa` | `0xA47F` | Tím pastel công nghệ. |
| **Đồ thị Kênh 1 (Scope Ch1 / Nhiệt độ)**| `#eab308` | `0xEA61` | Màu Vàng Neon rực rỡ. |
| **Đồ thị Kênh 2 (Scope Ch2 / Công suất)**| `#06b6d4` | `0x05B5` | Màu Xanh Cyan phát quang. |
| **Cảnh Báo Nguy Hiểm / Nút Kill** | `#ef4444` | `0xF220` | Đỏ Neon cảnh báo khẩn cấp. |

---

## 2. Bố Cục Không Gian & Cây Điều Hướng 9 Trang (9-Page Hierarchical Map)

Màn hình được thiết kế full-screen 1024x600. Người dùng có thể chuyển trang tức thì bằng cách **vuốt từ mép phải sang trái (hoặc bấm vào dải cảm ứng bên phải)** để mở thanh menu trượt:

```
[Mép phải màn hình: Vuốt sang trái] ──► Mở Navigation Drawer (Menu Trượt 280px)
                                         ├── Page 0: Dashboard Home & Weather
                                         ├── Page 1: Dual Oscilloscope 100 MSPS
                                         ├── Page 2: Digital Multimeter (DMM)
                                         ├── Page 3: Goot RX-80HRT Solder Station
                                         ├── Page 4: Signal / DDS Wave Generator
                                         ├── Page 5: Macro Deck & Multi-touch Pad
                                         ├── Page 6: Device Manager & Device Selector
                                         ├── Page 7: Task Manager & Resource Monitor (Top 10 Tasks + 0.8s Pop-up)
                                         └── Page 8: SSH Terminal Console (Interactive PTY Shell)
```

*   **Thanh Tiêu Đề Toàn Cục (Header Bar - Cao 50px):**
    *   Tọa độ: $X=0, Y=0 \rightarrow W=1024, H=50$.
    *   Bên trái: Tiêu đề trang hiện tại (Font 24px Neon White).
    *   Bên phải:
        *   Nút **`☰ MENU`** ($X=770, Y=10, W=70, H=30$): Mở Drawer trượt.
        *   Nút **`< BACK`** ($X=850, Y=10, W=70, H=30$): Trở về trang trước đó.
        *   Nút **`HOME`** ($X=930, Y=10, W=70, H=30$): Nhảy thẳng về Page 0 Dashboard.

---

## 3. Đặc Tả Chi Tiết Giao Diện Từng Trang (Page Specifications)

### Page 0: Dashboard Home & Weather Monitor
*   **Đồng Hồ Số & Thời Gian Thực (NTP Sync):** VP `0x0010` (Giờ:Phút:Giây), VP `0x0014` (Ngày/Tháng/Năm).
*   **Widget Thời Tiết OpenWeather:** VP `0x0020` (Nhiệt độ ngoài trời), VP `0x0022` (Độ ẩm), VP `0x0024` (Mã icon thời tiết), VP `0x0026` (Chỉ số không khí AQI).
*   **System Status Card:** Hiển thị IP Wi-Fi, trạng thái kết nối trạm hàn, điện áp nguồn cấp 24V.

### Page 1: Dual Oscilloscope (Máy Hiện Sóng 2 Kênh 100 MSPS)
*   **Khung Lưới Đồ Thị Dạng Sóng (Scope Grid Canvas):**
    *   Tọa độ: $X=30, Y=70, W=750, H=480$ (Lưới 10x8 Division).
    *   Hiển thị đồng thời dạng sóng **Ch1 (Màu Vàng)** và **Ch2 (Màu Xanh Cyan)** ở tốc độ quét 60 FPS.
*   **Bảng Thông Số Tự Động (Auto Measurements Readout):**
    *   VP `0x0100` ($V_{pp}$ Ch1), VP `0x0102` ($V_{rms}$ Ch1), VP `0x0104` (Tần số $F$ Ch1).
    *   VP `0x0110` ($V_{pp}$ Ch2), VP `0x0112` ($V_{rms}$ Ch2), VP `0x0114` (Tần số $F$ Ch2).
*   **Cụm Phím Chức Năng Cảm Ứng (Touch Controls):**
    *   Nút chọn Timebase: `[ 1us ]`, `[ 10us ]`, `[ 1ms ]`, `[ 10ms ]`, `[ 100ms ]`.
    *   Nút chọn thang đo Volts/Div: `[ 50mV ]`, `[ 500mV ]`, `[ 1V ]`, `[ 5V ]`, `[ 10V ]`.
    *   Nút chế độ: `[ RUN / STOP ]`, `[ AUTO SET ]`, `[ SINGLE TRIGGER ]`, `[ FFT SPECTRUM ]`.

### Page 2: Digital Multimeter (Đồng Hồ Vạn Năng DMM)
*   **Màn Hình Hiển Thị Số Khổng Lồ (Large Digit Display):**
    *   VP `0x0200` (Giá trị đo số to 72px phong cách Neon), VP `0x0204` (Đơn vị đo: `V DC`, `V AC`, `Ω`, `kΩ`, `MΩ`, `uF`, `mA`, `A`).
*   **Thanh Đo Vạch Tốc Độ Cao (Analog Bargraph):** VP `0x0210` (Thanh bar quét mượt tỉ lệ $0 - 100\%$).
*   **Cụm Phím Chọn Chức Năng Đo:**
    *   `[ V DC ]` (Đo áp 1 chiều), `[ V AC True RMS ]` (Đo áp xoay chiều).
    *   `[ RESISTANCE (Ω) ]` (Đo điện trở), `[ BEEP CONTINUITY ]` (Đo thông mạch bíp còi).
    *   `[ DIODE / LED ]` (Đo sụt áp Diode), `[ CAPACITOR ]` (Đo dung lượng tụ).
    *   `[ HOLD ]` (Khóa số đo), `[ REL ZERO ]` (Trừ điểm chuẩn 0).

### Page 3: Goot RX-80HRT Smart Soldering Station
*   **Hiển Thị Nhiệt Độ Cốt Lõi:**
    *   VP `0x0300`: **Nhiệt độ thực tế mũi Goot ($T_{act}$)** - Font khổng lồ 96px màu Vàng rực rỡ ($100^\circ\text{C} - 450^\circ\text{C}$).
    *   VP `0x0302`: **Nhiệt độ cài đặt ($T_{set}$)** - Màu Cyan.
*   **Đồ Thị Nhiệt Độ Thời Gian Thực & Công Suất:**
    *   VP `0x0310`: Vòng cung tròn hiển thị % công suất cấp cho mũi hàn ($0 - 100\%$).
    *   VP `0x0320`: Đồ thị đường cong ổn định nhiệt độ theo thời gian thực.
*   **Cụm Phím Điều Khiển Nhiệt Độ Nhanh:**
    *   Nút Preset 1 chạm: **`[ 250°C ]`**, **`[ 300°C ]`**, **`[ 350°C ]`**, **`[ 400°C ]`**.
    *   Nút tinh chỉnh: **`[ +5°C ]`**, **`[ -5°C ]`**.
    *   Nút công suất cực đại: **`[ BOOST +50°C ]`** (tự động hồi về sau 30 giây).
    *   Nút trạng thái: **`[ HEAT ON / OFF ]`**, **`[ SLEEP STANDBY ]`**.

### Page 4: Signal / DDS Waveform Generator
*   **Màn Hình Dạng Sóng & Tần Số:**
    *   VP `0x0400` (Tần số phát: $1\text{ Hz} - 50\text{ kHz}$), VP `0x0404` (Điện áp đỉnh $V_{pp}: 0 - 3.3\text{V}$), VP `0x0406` (Duty Cycle $0 - 100\%$).
*   **Nút Chọn Dạng Sóng:**
    *   `[ SINE WAVE ]` (Sóng Sin), `[ SQUARE / PWM ]` (Sóng Vuông), `[ TRIANGLE ]` (Tam Giác), `[ SAWTOOTH ]` (Răng Cưa).

### Page 5: Macro Deck & Multi-touch Touchpad
*   **Bàn Rê Chuột Đa Điểm (Precision Touchpad Area):** Tọa độ $X=150, Y=120, W=720, H=320$ (Hỗ trợ 4 ngón tay, tap chuột trái/phải).
*   **Phím Tắt Macro & Stream Deck:**
    *   Hàng nút âm lượng: `[ MUTE ]`, `[ VOL - ]`, `[ VOL + ]`.
    *   Hàng nút ứng dụng: `[ OPEN TERMINAL ]`, `[ OBS RECORD ]`, `[ SCREENSHOT ]`.

### Page 6: Device Manager & Device Selector
*   **Bảng Danh Sách Thiết Bị Mạng:**
    *   VP `0x0600` (Danh sách IP, Tên thiết bị, Địa chỉ MAC tìm thấy trong mạng LAN/Wi-Fi qua mDNS/ARP).
*   **Nút Chức Năng:**
    *   Nút **`[ OPEN SELECTOR ]`**: Mở danh sách chọn máy chủ mục tiêu.
    *   Nút **`[ SELECT TARGET ]`**: Khóa mục tiêu và chuyển sang Page 7 Resource Monitor.

### Page 7: Task Manager & Resource Monitor (Top 10 Tasks + 0.8s Long-Press Pop-up)
*   **Đồ Thị Quét Tải Thời Gian Thực (1 Hz Polling):**
    *   VP `0x0710`: **% CPU Usage** (Hiển thị số to + Đồ thị dạng sóng cập nhật 1s/lần).
    *   VP `0x0712`: **% RAM Usage** & Dung lượng RAM đã dùng (MB / GB).
    *   VP `0x0714`: **Nhiệt độ CPU (°C)**.
*   **Bảng Danh Sách Top 10 Tiến Trình Ngốn Tài Nguyên Nhất (Top 10 Tasks Table):**
    *   VP `0x0720 - 0x07B0`: Mảng 10 dòng tiến trình (Mỗi dòng gồm: Tên Task, PID, % CPU, % RAM).
*   **Cơ Chế Nhấn Giữ 0.8 Giây (800ms Long-Press Action Modal):**
    *   Người dùng chạm giữ vào bất kỳ dòng nào trong 10 task đủ **0.8 giây** $\rightarrow$ Hộp thoại Pop-up Action Modal bung ra ngay giữa màn hình:
        *   Hiển thị thông tin: `Tiến trình: <Process_Name> | PID: <PID>`
        *   Nút **`[ 🔥 KILL TASK ]`** (Màu Đỏ Neon): Gửi lệnh `kill -9 <PID>` (Linux) hoặc `Stop-Process -Id <PID> -Force` (Windows).
        *   Nút **`[ 🔄 RESTART TASK ]`** (Màu Vàng): Gửi lệnh khởi động lại dịch vụ.
        *   Nút **`[ ✕ CANCEL ]`**: Đóng Pop-up.
    *   Nút **`[ 💻 OPEN TERMINAL ]`** (Góc dưới): Nhảy thẳng sang Page 8 SSH Terminal Console.

### Page 8: SSH Terminal Console (Interactive PTY Shell)
*   **Ma Trận Ký Tự Dòng Lệnh Trực Tiếp (ASCII Display Matrix):**
    *   VP `0x0800` (Mảng văn bản ASCII 80 cột x 25 dòng hiển thị log, bash/powershell prompt).

---

## 4. Bảng Phân Bổ Biến Nhớ DWIN (DWIN VP/SP Variable Map)

| Địa Chỉ Biến (VP) | Kiểu Dữ Liệu | Chiều Dài (Words) | Chức Năng Hệ Thống |
| :--- | :--- | :---: | :--- |
| `0x0000 - 0x000F` | System Registers | 16 | Đổi trang, độ sáng màn hình, âm lượng còi bấm. |
| `0x0010 - 0x002F` | NTP & Weather | 32 | Giờ phút giây, ngày tháng năm, nhiệt độ, độ ẩm, AQI. |
| `0x0100 - 0x014F` | Dual Oscilloscope | 80 | $V_{pp}, V_{rms}, Freq$, Timebase, Thang đo Ch1/Ch2. |
| `0x0200 - 0x024F` | Digital Multimeter | 80 | Giá trị đo DMM, Đơn vị đo, Thanh Bargraph, Mode. |
| `0x0300 - 0x034F` | Goot Soldering | 80 | Nhiệt độ thực $T_{act}$, Nhiệt độ đặt $T_{set}$, % Power, Sleep/Boost. |
| `0x0400 - 0x044F` | Signal Generator | 80 | Tần số phát, Loại sóng, $V_{pp}$, Duty Cycle. |
| `0x0500 - 0x054F` | Touchpad & Macro | 80 | Tọa độ $X,Y$ ngón tay, Cờ Click chuột, Mã phím Macro. |
| `0x0600 - 0x06FF` | Device Manager | 256 | Danh sách thiết bị quét được trong mạng Wi-Fi/LAN. |
| `0x0710 - 0x071F` | System Metrics | 16 | % CPU, % RAM, Nhiệt độ CPU (Cập nhật chu kỳ 1s). |
| `0x0720 - 0x07BF` | Top 10 Tasks Array | 160 | Mảng 10 dòng tiến trình (Tên, PID, % CPU, % RAM). |
| `0x07C0 - 0x07CF` | Long-Press Modal | 16 | Tọa độ chạm, PID được chọn, Mã lệnh Kill/Restart. |
| `0x0800 - 0x0FFF` | SSH Terminal Matrix | 2048 | Vùng đệm 80x25 ký tự hiển thị màn hình Terminal. |
