# MakerStation HMI: Bản Đặc Tả Kiến Trúc Kỹ Thuật Toàn Diện (Master Architecture Plan)

**MakerStation HMI** là trạm đo kiểm, gia công điện tử và điều khiển kỹ thuật thông minh tất-cả-trong-một (All-in-One Smart Engineering Lab Station) sử dụng màn hình màu cảm ứng công nghiệp **DWIN DGUS II 7" (1024x600 IPS)**, vi điều khiển kép **Raspberry Pi RP2350 (Dual ARM Cortex-M33 @ 300MHz)** và vi điều khiển mạng không dây **ESP32-C5 (Wi-Fi 6 2.4/5GHz + BLE 5.0)**.

---

## 1. Phân Bổ Nhiệm Vụ & Tài Nguyên Đa Vi Điều Khiển (Multi-MCU Architecture)

Hệ thống được thiết kế theo mô hình phân tán 3 khối xử lý độc lập để đảm bảo hiệu năng thời gian thực (Hard Real-Time), không có độ trễ:

```
┌─────────────────────────────────────────────────────────────────────────────┐
│                          MAKERSTATION HMI PLATFORM                          │
├───────────────────────────────┬─────────────────────────────────────────────┤
│   RP2350 (Master Controller)  │            ESP32-C5 (Network Coprocessor)   │
│   Dual ARM Cortex-M33 300MHz  │            RISC-V 32-bit 240MHz             │
│ ┌───────────────────────────┐ │ ┌─────────────────────────────────────────┐ │
│ │ Core 0: Hardware Engine   │ │ │ Wi-Fi 6 Dual-Band & BLE 5.0 Mesh        │ │
│ │ - Dual Scope 100MSPS DMA  │ │ │ Cross-Platform SSH Telemetry (1s Poll)  │ │
│ │ - Digital Multimeter (DMM)│ │ │ - Linux: top / free / kill -9           │ │
│ │ - DDS Signal Generator    │ │ │ - Windows: PowerShell / Stop-Process    │ │
│ │ - Universal Smart IR Rem. │ │ │ Top 10 Tasks Parsing & Long-press (0.8s)│ │
│ ├───────────────────────────┤ │ │ Interactive PTY SSH Terminal Server     │ │
│ │ Core 1: Master HMI & Goot │ │ │ Web Dashboard & Safe Dual-Bank OTA      │ │
│ │ - DWIN UART0 60 FPS Render│ │ │ Flash NVS Encrypted Config Database     │ │
│ │ - ESP32 UART1 Telemetry   │ │ └─────────────────────────────────────────┘ │
│ │ - Goot RX-80HRT PID 50Hz  │ │                      ▲                      │
│ │ - Thermal Runaway Guard   │ │                      │ High-Speed UART1 (921600 bps)
│ └───────────────────────────┘ └──────────────────────┼──────────────────────┘
└───────────────────────────────┬──────────────────────┘
                                │ UART0 (921600 bps)
                                ▼
         ┌─────────────────────────────────────────────┐
         │     DWIN DGUS II 7.0" (1024x600 IPS)        │
         │   - Ultra-smooth 60 FPS Cyberpunk UI Engine │
         │   - Real-time Scope Trace & DMM Readout     │
         │   - Top 10 Tasks List + 0.8s Long-Press Pop │
         │   - Right-side Swipe Navigation Drawer      │
         └─────────────────────────────────────────────┘
```

---

## 2. Đặc Tả Chi Tiết 7 Khối Chức Năng Cốt Lõi

### Khối 1: Máy Hiện Sóng 2 Kênh Siêu Tốc (Dual Oscilloscope 100 MSPS)
*   **Chip ADC:** `AD9288` (Dual Channel 8-bit, 100 MSPS) giao tiếp qua bus dữ liệu song song 8-bit.
*   **Tầng Tiền Khuếch Đại (AFE):** Op-Amp băng thông cao `OPA656` / `AD8066` đạt trở kháng chuẩn $1\text{ M}\Omega \parallel 15\text{ pF}$ tương thích mọi que đo BNC 1X/10X/100X.
*   **Dải Điện Áp Đo Được:**
    *   *Chế độ 1X:* $0\text{V} - 3.3\text{V}$ (Đo vi điều khiển, xung logic cực mịn).
    *   *Chế độ 20X / 100X:* $0\text{V} - 60\text{V}$ và tối đa $\pm 400\text{V}$ qua mạch suy giảm chuyển mạch Analog Switch.
*   **Cơ Chế Thu Dữ Liệu:** Khối **PIO0 & PIO1** của RP2350 hút dữ liệu 100 MB/s trực tiếp vào bộ đệm Ring Buffer của DMA, tính toán Trigger Edge và nạp lên DWIN DGUS theo dạng đường cong mượt 60 FPS.

### Khối 2: Đồng Hồ Vạn Năng Số Thông Minh (Digital Multimeter - DMM)
*   **Điện Áp DC/AC:** Đo $0\text{V} - 60\text{V}$ DC và AC True-RMS ($10\text{Hz} - 100\text{kHz}$).
*   **Điện Trở ($\Omega$) & Tụ Điện ($C$):** Nguồn dòng chuẩn ($10\ \mu\text{A}, 1\text{mA}, 10\text{mA}$) đo dải $0.1\ \Omega - 10\text{ M}\Omega$ và $10\text{ pF} - 1000\ \mu\text{F}$.
*   **Thông Mạch BEEP Siêu Tốc:** Bộ so sánh ngắt phần cứng `LM393`, bíp tức thì còi Buzzer (GPIO 21) khi điện trở $< 30\ \Omega$ (độ trễ $< 1\text{ ms}$).
*   **Bảo Vệ Ngõ Vào:** Cầu chì PPTC tự phục hồi + Diode TVS kẹp áp bảo vệ an toàn khi cắm nhầm điện áp.

### Khối 3: Trạm Hàn Thông Minh Mũi Goot RX-80HRT (Smart Soldering Controller)
*   **Mũi Hàn Tương Thích:** Mũi cartridge tích hợp gia nhiệt và can nhiệt **Goot RX-80HRT** ($4.0\ \Omega$, 24V / 72W - 80W).
*   **Cảm Biến Nhiệt Can Nhiệt:** Bộ khuếch đại vi sai trôi nhiệt cực thấp `AD8551` / `INA180` đọc điện áp $0 - 15\text{ mV}$ từ chân can nhiệt mũi Goot.
*   **Tầng Công Suất Lái PWM:** N-MOSFET công suất cao `AOD4184` ($R_{DS(on)} < 4.5\text{ m}\Omega$, 30V/50A) băm xung PWM 50Hz.
*   **Thuật Toán PID:** Chạy vòng lặp độc lập trên **Core 1** của RP2350, ổn định nhiệt độ chuẩn $\pm 1^\circ\text{C}$, hỗ trợ tính năng **Auto-Sleep / Standby** khi gác tay hàn và **Thermal Runaway Protection** (tự ngắt khẩn cấp khi đứt cảm biến).

### Khối 4: Máy Phát Hàm Sóng Mẫu (DDS / Function Generator)
*   **Mạch Chuyển Đổi DAC:** Mạng điện trở R-2R Ladder 8-bit trên GPIO 8 - 15 kết hợp bộ lọc tích cực Active Low-pass Filter.
*   **Dạng Sóng Phát Được:** Sóng Sin, Tam giác, Răng cưa ($1\text{ Hz} - 50\text{ kHz}$) và Xung vuông PWM Logic ($1\text{ Hz} - 20\text{ MHz}$).

### Khối 5: Bàn Phím Macro Deck & Touchpad Đa Điểm
*   **Giao Thức USB:** Cổng Type-C kết nối máy tính dưới dạng thiết bị USB Composite (USB CDC Serial + USB HID Keyboard/Mouse).
*   **Touchpad 4 Ngón:** Bàn rê chuột cảm ứng đa điểm trực tiếp trên màn hình DWIN, hỗ trợ click chuột trái, phải, cuộn trang.
*   **Macro Keypad:** Các nút phím tắt điều khiển âm lượng, độ sáng, OBS Studio, mở terminal nhanh.

### Khối 6: Quản Lý Thiết Bị, Top 10 Tasks & Long-Press Pop-up (Windows & Linux SSH Telemetry)
*   **Tần Suất Quét Đo Đạc:** **`1.0 Giây / 1 Lần (1 Hz Polling)`** qua kênh SSH non-interactive (xác thực Password hoặc SSH Key lưu trong NVS).
*   **Thu Thập Top 10 Tiến Trình Nặng Nhất:**
    *   *Linux / macOS:* `ps -eo pid,comm,%cpu,%mem --sort=-%cpu | head -n 11 | tail -n 10`
    *   *Windows PowerShell:* `Get-Process | Sort-Object CPU -Descending | Select-Object -First 10 Id,ProcessName,CPU,WorkingSet64`
*   **Cơ Chế Nhấn Giữ 0.8 Giây (800ms Long-Press Action Modal):**
    *   Chạm giữ bất kỳ dòng tiến trình nào trong 800ms $\rightarrow$ Màn hình bung Pop-up hành động.
    *   *Lệnh Kill khẩn cấp:* `kill -9 <PID>` (Linux) hoặc `Stop-Process -Id <PID> -Force` (Windows).
    *   *Lệnh Restart:* `kill -HUP <PID>` / `systemctl restart` (Linux) hoặc `Restart-Service` (Windows).
*   **Phương Thức Dự Phòng USB Type-C:** Khi cắm cáp USB vào máy tính Windows, tiến trình nền tự động đồng bộ Top 10 task qua cổng COM ảo mà không cần SSH.

### Khối 7: SSH Terminal Console (Interactive PTY Shell)
*   Mở phiên PTY Shell tương tác toàn phần (`/bin/bash`, `/bin/sh` hoặc `powershell.exe`).
*   Hiển thị ma trận văn bản ASCII 80x25 trên DWIN 7", gõ lệnh trực tiếp từ bàn phím USB cắm vào RP2350.

### Khối 8: Điều Khiển Hồng Ngoại Vạn Năng (Universal Smart IR Remote Hub)
*   **Bộ Phát IR TX (PIO0 38kHz Carrier):** Băm sóng mang chuẩn 38kHz trên chân **GPIO 22** phát xa xuyên phòng.
*   **Mắt Thu IR RX (VS1838B Learning):** Bắt và giải mã xung micro-giây trên chân **GPIO 23** cho phép học bất kỳ remote nào.
*   **Cơ Sở Dữ Liệu Tích Hợp:** Điều khiển Điều hòa (Daikin, Panasonic, LG, Casper, Midea), Tivi (Sony, Samsung, LG, TCL), Quạt điện, Máy chiếu phòng lab.

---

## 3. Sơ Đồ Phân Bổ Chân Phần Cứng (RP2350 Hardware Pinout)

| Chân RP2350 | Tên Tín Hiệu / Chức Năng | Kết Nối Ngoại Vi |
| :--- | :--- | :--- |
| **GPIO 0** | `UART0_TX` | Chân RX của màn hình DWIN 7" (921600 bps) |
| **GPIO 1** | `UART0_RX` | Chân TX của màn hình DWIN 7" (921600 bps) |
| **GPIO 2** | `SPI0_SCK` | Chân Clock 25 MHz sang ESP32-C5 |
| **GPIO 3** | `SPI0_TX (MOSI)` | Gửi lệnh điều khiển sang ESP32-C5 (Full-Duplex) |
| **GPIO 4** | `SPI0_RX (MISO)` | Nhận Top 10 Tasks / Telemetry từ ESP32-C5 |
| **GPIO 5** | `SPI0_CSn` | Chip Select kích hoạt ESP32-C5 |
| **GPIO 6** | `ESP_IRQ_IN` | Chân nhận ngắt Handshake khi ESP32 có dữ liệu mới |
| **GPIO 7** | `SCOPE_CTRL` | Điều khiển Attenuator / Relay chọn thang đo 1X/20X |
| **GPIO 8 - 15**| `DDS_DAC_D0..D7` | Mạng điện trở R-2R phát sóng mẫu Analog DDS |
| **GPIO 16 - 21**| `SCOPE_DATA_D0..D5` | Bus dữ liệu song song ADC (PIO0 DMA) |
| **GPIO 22** | `IR_TX_OUT` | LED phát hồng ngoại băm xung 38kHz (PIO0) |
| **GPIO 23** | `IR_RX_IN` | Mắt thu hồng ngoại VS1838B học lệnh |
| **GPIO 24** | `SCOPE_CLK_OUT` | Xung Clock 100MHz cấp cho ADC |
| **GPIO 25** | `LED_BUILTIN` | Đèn LED báo nhịp tim hệ thống (Heartbeat LED) |
| **GPIO 26** | `ADC0_IN` | Ngõ vào đo điện áp DMM / Oscilloscope kênh phụ |
| **GPIO 27** | `ADC1_IN` | Ngõ vào đo can nhiệt mũi Goot RX-80HRT qua Op-Amp `AD8551` |
| **GPIO 28** | `GOOT_PWM_OUT` | Xung PWM điều khiển MOSFET gia nhiệt tay hàn Goot |
| **GPIO 29** | `BUZZER_OUT` | Còi chip thông mạch BEEP (PWM Tone) |


---

## 4. Cơ Chế Nạp Flash & Cứu Hộ Mạch Nạp Chéo Toàn Diện (Cross-Flashing & Dual-OTA)

Hệ thống được thiết kế theo cơ chế **Mạch Nạp Chéo 2 Chiều Toàn Diện (Mutual Cross-Flashing & Wireless OTA)** triệt tiêu hoàn toàn nguy cơ brick thiết bị:

1. **RP2350 Nạp Flash Cứu Hộ Cho ESP32-C5 (Mạch Nạp USB-to-UART Bridge Tích Hợp):**
   - **Tuyến kết nối:** `RP2350 GPIO 8 (TX1) / GPIO 9 (RX1)` nối UART0 của ESP32; `GPIO 20` nối `EN` (Reset) và `GPIO 21` nối `IO9` (Boot pin RISC-V).
   - **Cách thức:** Khi cắm cáp USB vào RP2350 và kích hoạt chế độ nạp, RP2350 tự động kéo `IO9 = LOW` và nhấp `EN` $\rightarrow$ ESP32-C5 rơi vào ROM Bootloader $\rightarrow$ RP2350 biến thành cầu nối USB-to-UART Bridge (921600 bps) cho `esptool.py` nạp thẳng firmware.
2. **ESP32-C5 Nạp Flash Không Dây Cho RP2350 (Mạch Nạp Onboard ARM SWD Programmer):**
   - **Tuyến kết nối:** `ESP32-C5 GPIO 4 (SWCLK)`, `GPIO 5 (SWDIO)` và `GPIO 6 (RP2350 RUN/RST)`.
   - **Cách thức:** Khi tải file `firmware.bin` lên Web Dashboard của ESP32 qua Wi-Fi 6 $\rightarrow$ ESP32 kéo chân `RUN = LOW`, gửi chuỗi đồng bộ ARM ADIv5 `0x79E7`, dừng CPU Cortex-M33 và ghi trực tiếp vào bộ nhớ Flash ngoài của RP2350 mà không cần cắm cáp.
3. **3 Phương Thức Nạp Flash Cho Màn Hình DWIN DGUS II 7" (T5L2 Flash):**
   - **Cách 1 (Thẻ nhớ MicroSD):** Copy thư mục `DWIN_SET` vào thẻ nhớ định dạng FAT32 (4096 bytes) $\rightarrow$ Cắm vào khe thẻ sau lưng màn hình $\rightarrow$ Cấp nguồn $\rightarrow$ Màn hình hiện xanh dương nạp xong $\rightarrow$ Rút thẻ nhớ.
   - **Cách 2 (Cầu nối DGUS Bridge qua RP2350):** Chạm nút `[ DGUS BRIDGE ]` trên DWIN $\rightarrow$ RP2350 nối thông USB PC thẳng vào UART0 màn hình $\rightarrow$ Mở phần mềm DGUS Tool trên PC bấm `Download` nạp trực tiếp không cần tháo thẻ nhớ.
   - **Cách 3 (Nạp không dây qua Web OTA):** Tải file giao diện `.bin` lên `http://makerstation.local/update_dwin` $\rightarrow$ ESP32-C5 đẩy qua SPI sang RP2350 $\rightarrow$ RP2350 ghi xuống Flash DWIN qua UART0.
4. **Nạp Firmware Trực Tiếp & Phục Hồi NVS:**
   - **RP2350:** Giữ nút `BOOTSEL` khi cắm USB $\rightarrow$ Kéo thả `firmware.uf2` vào ổ đĩa ảo `RPI-RP2`.
   - **ESP32-C5:** Dual-Bank Safe OTA (`ota_0` / `ota_1`) tự động Rollback an toàn nếu lỗi khởi động.
   - **NVS:** Lưu trữ tối đa 10 profile Wi-Fi ưu tiên, thông số hiệu chuẩn máy hiện sóng, nhiệt độ trạm hàn và cấu hình SSH.

---

## 5. Quy Chuẩn Quản Lý Wi-Fi Thông Minh & Tự Động Khôi Phục (Smart Wi-Fi Manager & Banner Alert Flow)

Hệ thống quản lý Wi-Fi trên ESP32-C5 tuân thủ quy tắc bảo mật và trải nghiệm người dùng tối ưu:

1. **Khi Mất Kết Nối Wi-Fi:**
   - Chuyển cờ trạng thái `WIFI_DISCONNECTED`, gửi bản tin sang RP2350 để **hiển thị Banner/Icon cảnh báo màu vàng trên thanh Header màn hình DWIN**.
   - Toàn bộ các chức năng đo đạc phần cứng (Oscilloscope, DMM, Trạm hàn Goot, Phát xung) tiếp tục chạy ở chế độ **Offline độc lập 100%**, không bị nghẽn hay gián đoạn.
2. **Cơ Chế Quét Ngầm Tự Động Kết Nối (Background Auto-Reconnect):**
   - ESP32-C5 thực hiện quét ngầm định kỳ 10 giây/lần.
   - Hễ phát hiện thấy bất kỳ mạng Wi-Fi nào đã từng lưu trong danh sách NVS $\rightarrow$ **Tự động kết nối lại ngay lập tức (Auto-Reconnect)**, tự động ẩn banner cảnh báo trên DWIN và khôi phục luồng SSH Telemetry 1.0s.
3. **Trường Hợp Không Phát Hiện Wi-Fi Quen Thuộc:**
   - Hệ thống **TUYỆT ĐỐI KHÔNG TỰ BẬT SoftAP/Captive Portal** gây chiếm sóng và phiền phức.
   - Giữ nguyên trạng thái Offline và tiếp tục quét ngầm.
   - Khi người dùng **chạm tay vào Banner cảnh báo Wi-Fi trên DWIN (`CMD_GOTO_WIFI`)**:
     - Màn hình DWIN bung danh sách các mạng Wi-Fi quét được xung quanh.
     - Kích hoạt **Bàn phím ảo DWIN 75%** để người dùng chọn mạng và nhập mật khẩu trực tiếp trên màn hình cảm ứng.

---

## 6. Sổ Tay Quy Trình Tương Tác Người Dùng (User Workflows Guide)

### Workflow 1: Quản Lý Tiến Trình PC & Kill Khẩn Cấp (Task Manager)
1. Trên màn hình DWIN, mở **Trang 7 (Process Monitor)** để xem danh sách Top 10 tiến trình nặng nhất (ESP32 kéo về qua SSH 1.0s/lần).
2. **Chạm & Giữ ngón tay 0.8 giây (Long-Press)** vào bất kỳ dòng tiến trình nào cần can thiệp.
3. Màn hình bung **Pop-up Hành Động**:
   - Chạm nút đỏ **`[ KILL -9 ]`**: RP2350 gửi lệnh SPI sang ESP32 $\rightarrow$ ESP32 thực thi lệnh ép đóng tiến trình PC tức thì.
   - Chạm nút vàng **`[ RESTART ]`**: Khởi động lại dịch vụ/tiến trình tương ứng.

### Workflow 2: Trạm Hàn Thông Minh Goot RX-80HRT & Tự Ngủ (Soldering Station)
1. **Bật nhiệt:** Chạm nút **`[ 350°C LEAD-FREE ]`** $\rightarrow$ Core 1 kích hoạt PID đốt nóng đạt 350°C chỉ trong 4 giây.
2. **Bù nhiệt mối hàn to:** Chạm nút đỏ **`[ BOOST +50°C ]`** $\rightarrow$ Nhiệt độ tăng vọt lên 400°C trong 30 giây để hàn diện tích lớn, sau 30 giây tự động trả về 350°C.
3. **Gác tay hàn:**
   - Đứng yên **3 phút** $\rightarrow$ Tự động hạ về **`STANDBY (200°C)`** chống cháy mũi hàn.
   - Đứng yên **10 phút** $\rightarrow$ Tự động ngắt điện hoàn toàn **`SLEEP (OFF)`** chống cháy nổ.
4. **Cầm tay hàn lên:** Cảm biến rung kích hoạt $\rightarrow$ Đốt lại 350°C chỉ mất đúng 3 giây!

### Workflow 3: Đo Đạc Đồng Hồ Vạn Năng Tự Động (Smart DMM Auto-Sense)
1. Cắm que đo vào cọc bắp chuối, giữ chế độ mặc định **`[ AUTO SENSE ]`**.
2. **Thao tác đo:**
   - Chạm que vào nguồn DC ($0 - 60\text{V}$) $\rightarrow$ Tự nhận diện và nhảy sang thang **V DC**.
   - Chạm que vào ổ điện lưới ($220\text{V AC}$) $\rightarrow$ Mạch ZMPT101B kích hoạt, tự nhảy sang **True-RMS V AC**.
   - Chập que kiểm tra thông mạch ($R < 30\ \Omega$) $\rightarrow$ Còi Buzzer (GPIO 29) **BÍP tức thì trong $0.1\text{ ms}$**.

### Workflow 4: Điều Khiển Hồng Ngoại & Học Lệnh (Smart IR Remote Hub)
1. **Điều khiển nhanh:** Vào trang **IR Remote**, chạm nút `[ BẬT ĐIỀU HÒA 24°C ]` hoặc `[ TẮT TIVI ]` $\rightarrow$ RP2350 PIO0 phát xung 38kHz qua LED IR (GPIO 22).
2. **Học lệnh Remote mới:**
   - Chạm nút **`[ HỌC LỆNH ]`** $\rightarrow$ Màn hình hiện thông báo sẵn sàng nhận tín hiệu.
   - Bấm nút trên remote gốc chĩa vào mắt thu VS1838B (GPIO 23) $\rightarrow$ Màn hình báo *"Đã học thành công!"* và lưu mã phím vào Flash NVS.

### Workflow 5: Cập Nhật Firmware Không Dây Toàn Trạm (Wireless Dual OTA)
1. Mở trình duyệt điện thoại/PC kết nối cùng Wi-Fi vào địa chỉ: `http://makerstation.local`.
2. Giao diện Web Dashboard hiển thị các tùy chọn:
   - Chọn file `firmware_rp2350.bin` $\rightarrow$ ESP32-C5 nạp SWD không dây cho RP2350.
   - Chọn file `firmware_c5.bin` $\rightarrow$ ESP32 tự nâng cấp Dual-Bank OTA.
   - Chọn file `dwin_ui.bin` $\rightarrow$ ESP32 đẩy qua SPI sang RP2350 để ghi xuống Flash màn hình DWIN 7".


