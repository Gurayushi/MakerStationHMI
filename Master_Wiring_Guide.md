# MakerStation HMI: Cẩm Nang Đấu Nối Phần Cứng (Master Wiring Guide)

Bảng chân trong tài liệu này **khớp với firmware** (`RP2350_Core/src`, `ESP32_C5_Net/src`). Nếu đổi chân, sửa cả hai nơi.

- **RP2350**: board 40 chân bán sẵn (Raspberry Pi Pico 2 / RP2350A). Chỉ có GP0–GP22 và GP26–GP28 ra chân; GP23/24/25/29 dùng nội bộ trên board (nguồn, LED, đo VSYS) **không dùng được**. GP26–GP28 là chân ADC, **không chịu 5 V**.
- **ESP32-C5**: board ESP32-C5-DevKitC-1, một nhân RISC-V 240 MHz.
- Toàn bộ logic giữa hai chip và màn hình là **3.3 V**.

---

## I. Kết nối giữa các chip và màn hình

```text
   ┌──────────────────────────────┐
   │   DWIN DGUS II 7" (T5L)      │
   └──────▲───────────────┬───────┘
     RX   │ 921600 bps    │ TX (sự kiện chạm, ACK)
   GP0 ───┘               └──► GP1
   ┌──────────────────────────────┐
   │  RP2350 (Pico 2), SPI master │
   │  Core 1: DWIN + SPI          │
   │  Core 0: dành cho scope/DDS  │
   └──┬─────┬─────┬─────┬─────────┘
   GP2 SCK GP3 MOSI GP4 MISO GP5 CS      SPI 10 MHz, mode 0, RP2350 hỏi mỗi 50 ms
      │     │     ▲     │
   ┌──▼─────▼─────┴─────▼─────────┐
   │ IO6   IO7   IO2   IO10        │
   │  ESP32-C5 (SPI slave)         │
   │  Wi-Fi, cảm biến I2C, IR,     │
   │  núm vặn EC11, TRẠM HÀN GOOT  │
   └───────────────────────────────┘
```

### 1. RP2350 ↔ ESP32-C5 (SPI)
| RP2350 | Tín hiệu | Chiều | ESP32-C5 | Ghi chú |
| :--- | :--- | :---: | :--- | :--- |
| **GP2** | SCK | → | **IO6** | 10 MHz |
| **GP3** | MOSI | → | **IO7** | Lệnh từ màn hình |
| **GP4** | MISO | ← | **IO2** | Telemetry (nhiệt độ hàn, DMM, Wi-Fi, núm vặn) |
| **GP5** | CS | → | **IO10** | |
| **GND** | GND | ↔ | **GND** | Bắt buộc |

Không có dây IRQ: RP2350 gửi một khung cố định mỗi 50 ms (lệnh hoặc POLL), ESP32 luôn trả telemetry trong cùng lượt đó. Khung có CRC16; khung lỗi bị bỏ, không thực thi. Định dạng khung: [`shared/makerstation_protocol.h`](shared/makerstation_protocol.h).

Dây SPI nên ngắn (< 15 cm). Nếu dây dài hoặc thấy lỗi CRC, hạ `MS_SPI_HZ` trong `shared/makerstation_protocol.h`.

### 2. RP2350 ↔ DWIN
| RP2350 | Tín hiệu | DWIN |
| :--- | :--- | :--- |
| **GP0** | UART0 TX | RX (DIN) |
| **GP1** | UART0 RX | TX (DOUT) |
| GND | GND | GND |

Baud **921600**, khớp `dgus_project.json`, `Config.ini`, `T5L_CONFIG.BIN`. Màn hình phải là bản UART mức **TTL 3.3 V**; bản RS232 cần mạch chuyển mức.

### 3. Nạp firmware
Mỗi chip nạp qua **cổng USB riêng trên board của nó** (Pico 2: giữ BOOTSEL khi cắm USB; ESP32-C5: cổng USB của DevKit). Không có mạch nạp chéo giữa hai chip.

---

## II. Chân RP2350 (Pico 2)

| Chân | Chức năng | Trạng thái firmware |
| :--- | :--- | :--- |
| GP0, GP1 | UART0 ↔ DWIN | Đã có |
| GP2–GP5 | SPI0 ↔ ESP32-C5 | Đã có |
| GP6–GP13 | Bus DAC 8 bit (R-2R) cho máy phát sóng | Dành sẵn, **chưa có firmware** |
| GP14–GP21 | Bus dữ liệu ADC 8 bit (1 kênh scope) | Dành sẵn, **chưa có firmware** |
| GP22 | Xung clock lấy mẫu cho ADC (PIO) | Dành sẵn, **chưa có firmware** |
| GP26 (ADC0) | Ngõ ra ZMPT101B (đo V AC) | Dành sẵn, **chưa có firmware** |
| GP27 | Ngõ ra DO của module LM393 thông mạch | Đã có (chỉ hiện chữ BEEP/OPEN trên màn) |
| GP28 | Còi báo thông mạch qua transistor | Dành sẵn, **chưa có firmware** |
| GP25 (trên board) | LED nhịp tim 1 Hz | Đã có |

Board Pico 2 chỉ đủ chân cho **1 kênh scope 8 bit + DAC 8 bit**. Muốn 2 kênh hoặc ADC/DAC 12–16 bit phải dùng board RP2350B (48 GPIO).

---

## III. Chân ESP32-C5

| Chân | Chức năng | Ghi chú |
| :--- | :--- | :--- |
| IO0 / IO1 | I2C SDA / SCL (ADS1115 0x48, INA226 0x40, SHT31 0x44) | Module có sẵn trở kéo lên 3.3 V |
| IO2, IO6, IO7, IO10 | SPI slave ↔ RP2350 | Xem mục I.1 |
| IO3 | Cảm biến rung SW-18020P trong tay hàn (về GND) | Dùng pull-up nội |
| IO4 / IO5 | EC11 pha A / pha B (về GND) | Pull-up nội |
| IO28 | EC11 nút nhấn (về GND) | Cũng là nút BOOT: **đừng giữ núm khi cắm điện** |
| IO8 | Mắt thu IR VS1838B (OUT) | Cấp VS1838B 3.3 V |
| IO9 | LED phát IR qua transistor NPN | Không lái LED IR thẳng từ chân GPIO |
| IO23 | Ngõ vào module MOSFET gia nhiệt | **Trở 10 kΩ kéo xuống GND** trên mạch |
| IO24 / IO25 / IO26 | MAX31855 SCK / SO / CS | Đọc bằng bit-bang |

Chi tiết trạm hàn: [`ESP32_C5_Net/src/soldering/soldering_hardware_guide.md`](ESP32_C5_Net/src/soldering/soldering_hardware_guide.md).

---

## IV. Nguồn

```text
   Nguồn 24 V DC ≥ 4 A ──┬──────────────────────► Heater mũi Goot (qua MOSFET)
                         │
                         └─► Buck 24 V → 5 V ≥ 3 A ──┬─► DWIN 7" (5 V)
                                                     ├─► Pico 2 (VSYS)
                                                     └─► ESP32-C5 DevKit (5 V)
   Các module cảm biến lấy 3.3 V từ board ESP32-C5.
```

1. **Mass chung:** GND của nguồn 24 V, buck, hai board và màn hình nối chung. Dòng heater (3–4 A) đi trên dây riêng, về thẳng cọc GND của nguồn, không chạy qua board.
2. Tụ 470–1000 µF / 35 V ngay cọc 24 V của mạch MOSFET.
3. Không cắm USB máy tính vào board khi đang bật nguồn 24 V mà chưa chắc chắn mass chung đúng.
