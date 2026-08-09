# MakerStation HMI

> **Trạm Đo Kiểm, Gia Công Điện Tử & Điều Khiển Kỹ Thuật Thông Minh Tất-Cả-Trong-Một**
> *(All-in-One Smart Engineering Lab Station & Maker Console)*

---

## 🌟 Tổng Quan Dự Án

**MakerStation HMI** là một trạm làm việc kỹ thuật cao cấp dành cho Kỹ sư Phần cứng, Thợ sửa chữa và Maker chuyên nghiệp. Thiết bị tích hợp đầy đủ các công cụ đo lường và gia công điện tử tối quan trọng vào trong một khối duy nhất với màn hình màu cảm ứng công nghiệp **DWIN DGUS II 7.0 inch (1024x600 IPS)** và phong cách **Dark-Mode Neon Cyberpunk**.

---

## ⚡ Các Tính Năng Kỹ Thuật Đỉnh Cao

1. **Dual Oscilloscope 100 MSPS (Máy hiện sóng 2 kênh):**
   - Sử dụng chip ADC chuyên dụng `AD9288` (Dual 8-bit 100 MSPS) kết hợp Op-Amp băng thông cao `OPA656` / `AD8066`.
   - Băng thông thực tế $20\text{ MHz} - 30\text{ MHz}$, quét sóng mượt mà 60 FPS, hỗ trợ FFT phân tích phổ tần số.
   - Thang đo mở rộng an toàn tới $60\text{V}$ (hoặc $\pm 400\text{V}$ qua que đo 10X/100X).

2. **Digital Multimeter (Đồng hồ vạn năng số DMM):**
   - Đo điện áp $V_{DC} / V_{AC}$ True RMS, điện trở ($0.1\ \Omega - 10\text{ M}\Omega$), tụ điện ($10\text{ pF} - 1000\ \mu\text{F}$), kiểm tra sụt áp Diode/LED.
   - Thông mạch siêu tốc (Continuity Buzzer) bíp tức thì $< 30\ \Omega$ không có độ trễ.

3. **Goot RX-80HRT Smart Soldering Station (Trạm hàn thông minh):**
   - Hỗ trợ dòng mũi hàn cartridge cao cấp **Goot RX-80HRT** ($4.0\ \Omega$, 24V / 72W - 80W) của Nhật Bản.
   - Thuật toán điều khiển nhiệt độ PID thời gian thực trên Core 1 của RP2350, nóng lên $350^\circ\text{C}$ chỉ trong 6 giây.
   - Tính năng tự động ngủ (Auto-Sleep / Standby) khi gác tay hàn và bảo vệ ngắt nhiệt khẩn cấp (Thermal Runaway Protection).

4. **DDS / Signal Function Generator (Máy phát hàm sóng mẫu):**
   - Phát sóng Sin, Tam giác, Răng cưa ($1\text{ Hz} - 50\text{ kHz}$) và xung vuông PWM Logic ($1\text{ Hz} - 20\text{ MHz}$).

5. **Macro Deck & Precision Touchpad (Bàn phím macro & Touchpad đa điểm):**
   - Bàn rê chuột cảm ứng 4 ngón trên màn hình 7", bàn phím macro điều khiển âm lượng, OBS Studio, phím tắt phần mềm.

6. **Device Manager, Wi-Fi 6 & SSH Terminal (Quản trị thiết bị mạng):**
   - Sử dụng chip **ESP32-C5 (Wi-Fi 6 2.4/5GHz + BLE 5.0)** quét mạng LAN, quản lý thiết bị thông minh, đồng bộ thời tiết NTP và truy cập dòng lệnh Terminal.

---

## 🛠️ Cấu Trúc Thư Mục Dự Án

```text
E:\MakerStation_HMI\
├── DGUS\                     # Tài nguyên DWIN DGUS (DWIN_SET, image)
├── RP2350_Core\              # Firmware vi điều khiển chính RP2350 (C/C++ Pico SDK)
├── ESP32_C5_Net\             # Firmware mạng ESP32-C5 (Wi-Fi 6, BLE, Web OTA)
├── tools\                    # Công cụ hỗ trợ (USB-to-UART Bridge, Simulator)
├── MakerStation_Architecture.md     # Bản đặc tả kỹ thuật kiến trúc toàn diện
└── MakerStation_UI_Architecture.md  # Bản đặc tả giao diện DWIN & Bảng biến VP/SP
```

---

## 🚀 Hướng Dẫn Sử Dụng Nhanh Bộ Công Cụ

*   **Chạy Trình Giả Lập Giao Diện (Web Simulator):** Mở tệp `tools/simulator.html` trên bất kỳ trình duyệt nào để trải nghiệm toàn bộ 8 trang giao diện và hiệu ứng vuốt mở ngăn kéo (Navigation Drawer).
*   **Mạch Nạp USB-to-UART Bridge:** Tệp nhị phân đã biên dịch sẵn `tools/rp2350_usb2uart/.pio/build/rp2350/firmware.uf2` dùng để nạp cho RP2350, biến nó thành mạch nạp siêu tốc cho màn hình DWIN.
