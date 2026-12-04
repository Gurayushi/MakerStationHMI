# MakerStation HMI: Kiến trúc kỹ thuật

Trạm đo và hàn điện tử dùng màn hình cảm ứng **DWIN DGUS II 7" (1024×600)**, **RP2350** (board Pico 2, 2 nhân Cortex-M33, 150 MHz) và **ESP32-C5** (1 nhân RISC-V 240 MHz, Wi-Fi 6 2.4/5 GHz).

Chân và đấu nối: [Master_Wiring_Guide.md](Master_Wiring_Guide.md). Thao tác: [workflow.md](workflow.md).

---

## 1. Phân việc giữa hai chip

```text
┌──────────────────────────────────┐   SPI 10 MHz, hỏi mỗi 50 ms   ┌──────────────────────────────────┐
│ RP2350 (Pico 2) – SPI master     │ ────────────────────────────► │ ESP32-C5 – SPI slave             │
│  Core 1: DWIN UART0 921600,      │ ◄──────────────────────────── │  Trạm hàn Goot (MAX31855 + PID)  │
│          SPI master, render 10Hz │   lệnh ↔ telemetry, CRC16     │  Cảm biến I2C: ADS1115, INA226,  │
│  Core 0: dành cho scope / DDS    │                               │    SHT31                         │
│          (chưa có), LED nhịp tim │                               │  Núm vặn EC11, hồng ngoại RMT    │
└───────────────┬──────────────────┘                               │  Wi-Fi (tự kết nối lại)          │
                │ UART0 921600                                     └──────────────────────────────────┘
                ▼
        DWIN DGUS II 7"
```

Lý do trạm hàn nằm trên ESP32-C5: board Pico 2 không còn đủ chân sau khi dành bus DAC/ADC cho scope và máy phát sóng; ESP32-C5 còn nhiều chân và đã có sẵn núm vặn.

---

## 2. Giao thức SPI

Định nghĩa duy nhất ở [`shared/makerstation_protocol.h`](shared/makerstation_protocol.h), cả hai firmware cùng include (`-I../shared`).

- Khung cố định: `5A A5 | cmd | len | payload | CRC16-MODBUS`, đệm tới bội số 4.
- Mỗi 50 ms RP2350 gửi một khung: lệnh đang chờ hoặc `POLL`. ESP32 luôn trả telemetry mới nhất trong cùng lượt. Không có dây IRQ.
- Khung sai CRC bị bỏ ở cả hai phía. Lệnh mất thì người dùng bấm lại; telemetry mất thì lượt sau có.
- Núm vặn gửi **tổng số nấc tích lũy** + số thứ tự sự kiện nút, nên mất một khung không làm sai số nấc.

| Lệnh | Payload | Việc ESP32 làm |
| :--- | :--- | :--- |
| `POLL` 0x02 | — | Không gì, chỉ trả telemetry |
| `SOLDER_SET_TARGET` 0x10 | uint16 °C | Đặt nhiệt độ, bật heater |
| `SOLDER_HEATER` 0x11 | uint8 0/1 | Bật/tắt heater, xóa lỗi |
| `SOLDER_BOOST` 0x12 | — | Boost 30 s |
| `WIFI_SCAN` 0x05, `WIFI_CONNECT` 0x06 | — / SSID + mật khẩu | Quét / kết nối (giao diện chưa gọi) |
| `KILL_PID` 0x03, `RESTART_PID` 0x04 | — | Chỉ ghi log: chưa có SSH client |

---

## 3. Trạng thái các khối

| Khối | Trạng thái |
| :--- | :--- |
| Trạm hàn Goot RX-80HRT | **Có**: MAX31855, PID 4 Hz, standby/sleep theo cảm biến rung, boost, tắt heater bằng timer phần cứng, watchdog, chốt lỗi cảm biến / quá nhiệt / không lên nhiệt. Có test trên PC. PID chưa tune trên mũi thật |
| DMM | **Có** V DC (ADS1115) và thông mạch (LM393). INA226 đọc được nhưng chưa hiển thị. V AC, Ohm, tụ: chưa |
| Cảm biến môi trường SHT31 | **Có**, hiện ở Dashboard |
| Núm vặn EC11 | **Có**: điều khiển trạm hàn |
| Wi-Fi | **Có** tự kết nối lại, quét nền; chưa có giao diện nhập mạng mới |
| Hồng ngoại | Có driver học/phát RMT; chưa có giao diện, chưa lưu |
| Máy hiện sóng, máy phát sóng | Chưa có. Pico 2 chỉ đủ chân cho 1 kênh 8 bit + DAC 8 bit |
| Task Manager / SSH Terminal | Chưa có (ESP32 chưa có SSH client) |
| Macro Deck USB HID, Web dashboard, OTA | Chưa có |

---

## 4. An toàn trạm hàn

1. Heater chỉ bật sau khi đọc được nhiệt độ hợp lệ trong chu kỳ đó, và tối đa 140 ms mỗi 250 ms.
2. `esp_timer` tắt heater đúng hạn kể cả khi task bị trễ.
3. Task watchdog reset ESP32 nếu task treo; trở 10 kΩ kéo cổng MOSFET xuống, heater tắt.
4. MAX31855 lỗi hoặc không trả lời → tắt và chốt lỗi. > 480 °C → tắt và chốt lỗi.
5. Cấp ~100 % trong 15 s khi còn thấp hơn target ≥ 50 °C mà nhiệt tăng < 15 °C → tắt và chốt lỗi.
6. Mất liên lạc với RP2350 không ảnh hưởng: trạm hàn vẫn điều khiển bằng núm vặn trên ESP32.

---

## 5. Nạp firmware

Mỗi chip nạp qua USB của board của nó (PlatformIO: `pio run -t upload` trong `RP2350_Core/` và `ESP32_C5_Net/`). Màn hình nạp bằng thẻ microSD (`DWIN_SET`). Không có nạp chéo, SWD qua Wi-Fi hay OTA.
