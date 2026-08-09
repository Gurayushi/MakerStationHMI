# MakerStation HMI: Cẩm Nang Quy Trình Vận Hành Toàn Diện (Master Workflow Guide)

Tài liệu này đóng vai trò là **Sổ tay hướng dẫn quy trình vận hành thực tế (Standard Operating Procedures & Workflows)** của trạm đo kiểm, gia công điện tử thông minh **MakerStation HMI**. Tài liệu mô tả chi tiết từng bước thao tác chạm trên màn hình DWIN 7", sự phối hợp liên nhân thời gian thực (RP2350 Core 0, Core 1) và cơ chế giao tiếp bus SPI cao tốc với chip mạng ESP32-C5.

---

## 🧭 MỤC LỤC CÁC QUY TRÌNH VẬN HÀNH

- [Chương 1: Quy Trình Khởi Động & Quản Lý Mạng Wi-Fi Thông Minh](#chương-1-quy-trình-khởi-động--quản-lý-mạng-wi-fi-thông-minh)
- [Chương 2: Quy Trình Giám Sát Tài Nguyên & Diệt Tiến Trình PC](#chương-2-quy-trình-giám-sát-tài-nguyên--diệt-tiến-trình-pc)
- [Chương 3: Quy Trình Vận Hành Trạm Hàn Mũi Goot RX-80HRT](#chương-3-quy-trình-vận-hành-trạm-hàn-mũi-goot-rx-80hrt)
- [Chương 4: Quy Trình Đo Đạc Đồng Hồ Vạn Năng Số Thông Minh (Smart DMM)](#chương-4-quy-trình-đo-đạc-đồng-hồ-vạn-năng-số-thông-minh-smart-dmm)
- [Chương 5: Quy Trình Đo Kiểm Máy Hiện Sóng 2 Kênh Siêu Tốc (Dual Scope)](#chương-5-quy-trình-đo-kiểm-máy-hiện-sóng-2-kênh-siêu-tốc-dual-scope)
- [Chương 6: Quy Trình Phát Sóng Mẫu DDS & Băm Xung PWM](#chương-6-quy-trình-phát-sóng-mẫu-dds--băm-xung-pwm)
- [Chương 7: Quy Trình Điều Khiển Hồng Ngoại Vạn Năng & Học Lệnh (Smart IR)](#chương-7-quy-trình-điều-khiển-hồng-ngoại-vạn-năng--học-lệnh-smart-ir)
- [Chương 8: Quy Trình Nạp Flash & Cứu Hộ Firmware 3 Chiều](#chương-8-quy-trình-nạp-flash--cứu-hộ-firmware-3-chiều)

---

## CHƯƠNG 1: QUY TRÌNH KHỞI ĐỘNG & QUẢN LÝ MẠNG WI-FI THÔNG MINH

### 1. Sơ đồ luồng trạng thái mạng:
```text
[CẤP NGUỒN TRẠM MAKERSTATION]
             │
             ├──► 1. Màn hình DWIN 7" hiện Dashboard (Trang 0) trong 0.5s
             ├──► 2. RP2350 Core 0 kích hoạt DMA Scope & DMM (Chế độ Standalone Offline)
             │
             ▼
[ESP32-C5 QUÉT BỘ NHỚ NVS TÌM PROFILE MẠNG (Tối đa 10 mạng)]
             │
             ├──► [TÌM THẤY WI-FI QUEN THUỘC TRONG TẦM QUÉT]
             │         │
             │         ▼
             │    [TỰ ĐỘNG KẾT NỐI LẠI NGAY (Auto-Reconnect)]
             │    - Ẩn banner cảnh báo trên DWIN Header.
             │    - Khởi chạy luồng SSH Telemetry 1.0s đồng bộ PC.
             │
             └──► [KHÔNG THẤY MẠNG QUEN THUỘC]
                       │
                       ▼
                  [GIỮ NGUYÊN OFFLINE - KHÔNG BẬT SOFTAP RÁC]
                  - Hiện Banner cảnh báo màu vàng trên Header DWIN (WIFI_DISCONNECTED).
                  - Tiếp tục quét ngầm định kỳ mỗi 10 giây.
```

### 2. Thao tác kết nối mạng Wi-Fi mới tại nơi làm việc:
1. **Bước 1:** Khi thấy Banner cảnh báo màu vàng trên đỉnh màn hình DWIN, chạm tay trực tiếp vào **Banner Cảnh Báo (`CMD_GOTO_WIFI`)**.
2. **Bước 2:** Màn hình tự động chuyển sang **Trang 8 (Wi-Fi Settings)** và kích hoạt lệnh `CMD_WIFI_SCAN` gửi sang ESP32-C5 qua SPI.
3. **Bước 3:** Danh sách các mạng quét được hiển thị trên bảng chọn. Chạm ngón tay chọn SSID mong muốn.
4. **Bước 4:** Màn hình DWIN tự động bung **Bàn phím ảo QWERTY 75%** ở nửa dưới màn hình.
5. **Bước 5:** Gõ mật khẩu Wi-Fi trực tiếp trên màn hình cảm ứng và bấm phím **`[ ENTER / CONNECT ]`**.
6. **Bước 6:** ESP32-C5 thực hiện bắt tay kết nối, lưu profile vào Flash NVS, và tự động ẩn Banner cảnh báo trở lại trạng thái `WIFI_CONNECTED`.

---

## CHƯƠNG 2: QUY TRÌNH GIÁM SÁT TÀI NGUYÊN & DIỆT TIẾN TRÌNH PC

### 1. Sơ đồ luồng thu thập và xử lý tiến trình:
```text
[MÁY TÍNH PC / WORKSTATION]
             │
             │ (Kênh SSH không dây qua Wi-Fi 6 - Chu kỳ 1.0 Giây)
             ▼
[ESP32-C5: BÓC TÁCH TOP 10 TIẾN TRÌNH NẶNG NHẤT]
- Linux: ps -eo pid,comm,%cpu,%mem --sort=-%cpu
- Windows: Get-Process | Sort-Object CPU -Descending
             │
             │ (Đẩy qua Bus SPI 25 MHz vào biến SystemTelemetryPacket)
             ▼
[RP2350 CORE 1: RENDER LÊN MÀN HÌNH DWIN 7" (VP 0x0400)]
```

### 2. Thao tác diệt tiến trình bị treo / quá tải CPU:
1. **Bước 1:** Trên màn hình DWIN, vuốt mở Drawer bên phải hoặc chọn **Trang 7 (Remote Process Monitor)**.
2. **Bước 2:** Quan sát danh sách 10 tiến trình chiếm nhiều CPU/RAM nhất (được cập nhật liên tục mỗi giây).
3. **Bước 3:** **Chạm và giữ ngón tay 0.8 giây (800ms Long-Press)** vào dòng tiến trình cần can thiệp (ví dụ: tiến trình render bị đơ).
4. **Bước 4:** Màn hình bung **Pop-up Hành Động Màu Đỏ / Vàng**:
   - Chạm nút đỏ **`[ KILL -9 ]`**: RP2350 Core 1 gửi gói tin SPI `CMD_KILL_PID` sang ESP32-C5 $\rightarrow$ ESP32 thực thi lệnh `kill -9 <PID>` (Linux) hoặc `Stop-Process -Id <PID> -Force` (Windows). Tiến trình bị đóng lập tức.
   - Chạm nút vàng **`[ RESTART ]`**: Gửi lệnh khởi động lại tiến trình/dịch vụ.
5. **Bước 5:** Bảng danh sách tự động cập nhật lại thông số sau khi tiến trình đã bị tiêu diệt.

---

## CHƯƠNG 3: QUY TRÌNH VẬN HÀNH TRẠM HÀN MŨI GOOT RX-80HRT

### 1. Sơ đồ kiểm soát nhiệt độ độc quyền trên Core 1:
```text
[RP2350 CORE 1: VÒNG LẶP PID CỨNG 50 HZ (20ms/LẦN)]
  ├── Ngắt PWM 4ms ➔ Đọc can nhiệt ADC1 (GPIO 27) qua Op-Amp AD8551
  ├── Tính toán sai số PID (Kp=12.5, Ki=1.8, Kd=4.2)
  ├── Băm xung MOSFET AOD4184 (GPIO 28) trong 16ms còn lại
  └── Đọc cảm biến rung SW-18020P (GPIO 22) phát hiện gác tay hàn
```

### 2. Các kịch bản sử dụng thực tế:
*   **Bắt đầu làm việc (Bật nhiệt):**
    - Chạm nút **`[ 350°C LEAD-FREE ]`** hoặc **`[ 300°C SMD ]`** trên Trang 3 $\rightarrow$ Mũi Goot đạt 350°C chuẩn xác chỉ trong **4 giây**.
*   **Hàn mối hàn to / Diện tích Mass lớn (Chế độ Boost):**
    - Chạm nút đỏ **`[ BOOST +50°C ]`** $\rightarrow$ Nhiệt độ vọt lên $400^\circ\text{C}$ trong vòng 30 giây để bù nhiệt cực mạnh. Sau 30 giây, máy tự động hạ êm về mức $350^\circ\text{C}$ ban đầu.
*   **Gác tay hàn vào giá đỡ (Cơ chế Tự Động Ngủ Thông Minh):**
    - Sau **3 phút** tay hàn nằm yên không có rung lắc $\rightarrow$ Máy tự động hạ nhiệt về **`STANDBY (200°C)`** để chống cháy mũi hàn và chống đen mũi.
    - Sau **10 phút** tiếp tục nằm yên $\rightarrow$ Máy ngắt điện hoàn toàn sang chế độ **`SLEEP (OFF)`** triệt tiêu $100\%$ nguy cơ cháy nổ.
*   **Cầm tay hàn lên làm việc tiếp:**
    - Cảm biến rung kích hoạt $\rightarrow$ Core 1 nhận tín hiệu thức dậy ngay lập tức, đốt từ 200°C lên 350°C chỉ mất đúng **3 giây**!

---

## CHƯƠNG 4: QUY TRÌNH ĐO ĐẠC ĐỒNG HỒ VẠN NĂNG SỐ THÔNG MINH (SMART DMM)

### 1. Thao tác đo Plug-and-Play (Zero-Soldering):
1. **Bước 1:** Cắm 2 que đo bắp chuối vào cọc đo DMM. Giữ nguyên chế độ mặc định **`[ AUTO SENSE ]`**.
2. **Bước 2:** Chạm que đo vào điểm cần kiểm tra:
   - **Đo Điện Áp Một Chiều (DC):** Đo từ $0.001\text{V}$ đến $60.00\text{V}$ $\rightarrow$ Máy tự nhận diện và hiển thị giá trị DC cực chuẩn qua chip ADC ADS1115 16-bit.
   - **Đo Điện Lưới Nhà (220V AC):** Đo từ $10\text{V}$ đến $250\text{V AC}$ $\rightarrow$ Biến áp cách ly ZMPT101B kích hoạt, màn hình tự động hiển thị giá trị **True-RMS AC** kèm tần số lưới điện (50Hz).
   - **Kiểm Tra Thông Mạch (Continuity Test):** Chập 2 đầu que đo ($R < 30\ \Omega$) $\rightarrow$ RP2350 Core 0 kích hoạt ngắt so sánh phần cứng, còi chip **Buzzer (GPIO 29) phát tiếng BÍP tức thì trong $0.1$ mili-giây** (Không hề có độ trễ như đồng hồ vạn năng thông thường).
   - **Đo Dòng & Công Suất DC (0 - 10A / 20A):** Cắm qua ngõ đo Shunt INA226 $\rightarrow$ Màn hình hiển thị đồng thời Dòng điện (A), Công suất tức thời (W) và Điện năng tiêu thụ (mAh).

---

## CHƯƠNG 5: QUY TRÌNH ĐO KIỂM MÁY HIỆN SÓNG 2 KÊNH SIÊU TỐC (DUAL SCOPE)

### 1. Thao tác vận hành trên màn hình DWIN 7":
1. **Bước 1:** Mở **Trang 1 (Dual Oscilloscope)**. Cắm que đo BNC 1X/10X vào kênh CH1 hoặc CH2.
2. **Bước 2:** Chạm nút **`[ AUTO-SET ]`** $\rightarrow$ Khối PIO0 RP2350 tự động quét dải biên độ và tần số tín hiệu, tự động căn chỉnh thang đo `Time/Div` và `Volt/Div` tối ưu nhất.
3. **Bước 3:** Chạm nút **`[ RUN / STOP ]`** để đóng băng dạng sóng phục vụ việc phân tích chi tiết.
4. **Bước 4:** Quan sát dải đo tự động hiển thị ở thanh dưới đáy màn hình:
   - Điện áp đỉnh - đỉnh: $V_{pp}$
   - Điện áp hiệu dụng: $V_{rms}$
   - Tần số xung: $\text{Freq}$ (Tối đa hiển thị rõ nét tới dải MHz)
   - Hệ số đầy xung: $\text{Duty Cycle (\%)} $

---

## CHƯƠNG 6: QUY TRÌNH PHÁT SÓNG MẪU DDS & BĂM XUNG PWM

### 1. Thao tác cấu hình máy phát xung:
1. **Bước 1:** Mở **Trang 4 (Signal Function Generator)**.
2. **Bước 2:** Chọn dạng sóng mong muốn bằng cách chạm vào các nút:
   - `[ SINE ∿ ]`: Sóng Sin chuẩn ($1\text{ Hz} - 50\text{ kHz}$) phục vụ kiểm tra âm thanh, Op-Amp.
   - `[ SQUARE ⎍ ]`: Xung vuông Logic ($1\text{ Hz} - 20\text{ MHz}$) phục vụ kích Clock vi điều khiển.
   - `[ TRIANGLE ⋀ ]`: Sóng Tam giác tuyến tính.
   - `[ SAWTOOTH ⩘ ]`: Sóng Răng cưa quét tần số.
3. **Bước 3:** Chọn biên độ điện áp ngõ ra: Chạm chọn các mức $100\text{mV}$, $1.0\text{V}$, $3.3\text{V}$, $5.0\text{V}$, $12\text{V}$ hoặc $24\text{V}$.
4. **Bước 4:** Chạm nút **`[ OUTPUT: ON ]`** màu xanh lá cây để kích hoạt phát sóng ra cọc BNC Analog Output.

---

## CHƯƠNG 7: QUY TRÌNH ĐIỀU KHIỂN HỒNG NGOẠI VẠN NĂNG & HỌC LỆNH (SMART IR)

### 1. Điều khiển thiết bị gia dụng & Phòng lab:
1. Mở **Trang IR Remote Hub**.
2. **Điều khiển Điều hòa (Air Conditioner):** Chọn hãng (Daikin, Panasonic, LG, Casper, Midea) $\rightarrow$ Chọn mức nhiệt độ $24^\circ\text{C}$ và bấm `[ GỬI LỆNH ]` $\rightarrow$ Khối PIO0 RP2350 băm sóng mang chuẩn 38kHz qua LED IR (GPIO 22) phát xa khắp phòng.
3. **Điều khiển Tivi & Quạt:** Bấm phím Nguồn, Tăng/Giảm âm lượng, Chuyển cổng HDMI hoặc Đảo gió quạt.

### 2. Quy trình Học Lệnh Remote Mới (IR Learning Mode):
1. **Bước 1:** Chạm nút **`[ BẮT ĐẦU HỌC LỆNH ]`** trên màn hình DWIN.
2. **Bước 2:** Màn hình chuyển sang trạng thái chờ: *"Đang lắng nghe... Hãy chĩa remote vào mắt thu trong vòng 8 giây"*.
3. **Bước 3:** Chĩa điều khiển gốc vào mắt thu **VS1838B (GPIO 23)** trên mặt trạm và bấm 1 nút cần học.
4. **Bước 4:** Mắt thu đo chính xác từng micro-giây thời lượng xung $\rightarrow$ Màn hình DWIN hiện thông báo *"Đã học thành công mã phím!"* và tự động lưu chuỗi xung vào bộ nhớ Flash NVS.
5. **Bước 5:** Nút bấm trên màn hình DWIN được gán mã mới và sẵn sàng phát lại bất kỳ lúc nào!

---

## CHƯƠNG 8: QUY TRÌNH NẠP FLASH & CỨU HỘ FIRMWARE 3 CHIỀU

### 1. Nạp giao diện Màn hình DWIN 7" không cần tháo thẻ nhớ (DGUS Bridge):
1. Trên màn hình DWIN, vào Cài đặt và chạm nút **`[ DGUS FLASH BRIDGE ]`**.
2. Cắm cáp USB Type-C từ máy tính PC vào cổng USB của RP2350.
3. Mở phần mềm **DGUS Tool trên máy tính**, chọn đúng cổng COM của RP2350.
4. Bấm nút **`Download`** trên phần mềm $\rightarrow$ Giao diện, hình ảnh, font chữ được nạp trực tiếp xuống Flash của màn hình DWIN qua UART0 tốc độ cao.

### 2. Nạp Firmware RP2350 Không Dây Qua Wi-Fi (Wireless SWD OTA):
1. Mở trình duyệt trên điện thoại hoặc máy tính truy cập: `http://makerstation.local`.
2. Tại mục **RP2350 Wireless Flash**, bấm chọn tệp tin `firmware_rp2350.bin`.
3. Bấm **`[ BẮT ĐẦU NẠP ]`**:
   - ESP32-C5 tự động kéo chân `RUN/RESET` của RP2350 xuống LOW.
   - ESP32-C5 sử dụng giao thức ARM SWD (chân SWCLK, SWDIO) ghi trực tiếp dữ liệu vào Flash của RP2350.
   - Sau khi ghi xong, ESP32 thả chân Reset để RP2350 khởi động lại chạy bản firmware mới mà **hoàn toàn không cần cắm dây cáp**!

### 3. Nạp Cứu Hộ ESP32-C5 Khi Bị Treo (USB-to-UART Rescue Bridge):
1. Cắm cáp USB từ PC vào RP2350.
2. RP2350 tự động kích hoạt chế độ nạp cứu hộ: Kéo chân `GPIO 21 (IO9) = LOW` và nhấp `GPIO 20 (EN)` để đưa ESP32-C5 vào ROM Bootloader.
3. Chạy lệnh `esptool.py` hoặc nạp qua PlatformIO/VS Code bình thường. RP2350 đóng vai trò là mạch nạp USB-to-UART trung gian tốc độ 921600 bps.
