# MakerStation HMI: Cẩm Nang Đấu Nối Phần Cứng Toàn Diện (Master Wiring Guide)

Tài liệu này hướng dẫn chi tiết sơ đồ chân, đường truyền bus tốc độ cao và cách đấu nối dây thực tế giữa tất cả các linh kiện, vi điều khiển và module trong trạm **MakerStation HMI**.

---

## I. SƠ ĐỒ KẾT NỐI LIÊN VI ĐIỀU KHIỂN & MÀN HÌNH (INTER-MCU & DISPLAY BUS)

```text
               ┌────────────────────────────────────────────────────────┐
               │           MÀN HÌNH CẢM ỨNG DWIN DGUS II 7"             │
               │                   (Chip T5L2 ASIC)                     │
               └───────────▲────────────────────────────────┬───────────┘
               (DIN / RX)  │                                │ (DOUT / TX)
                           │ UART0 TX (921600 bps)          │ UART0 RX (Sự kiện chạm)
                           │ GPIO 0                         │ GPIO 1
               ┌───────────┴────────────────────────────────▼───────────┐
               │              RASPBERRY PI RP2350 (MASTER)              │
               │  ┌────────────────────────┐┌────────────────────────┐  │
               │  │ CORE 0: HARDWARE LAB   ││ CORE 1: HMI & SOLDERING│  │
               │  │ - Scope DMA 100MSPS    ││ - DWIN 60 FPS Render   │  │
               │  │ - DMM I2C (ADS1115)    ││ - Trạm hàn Goot PID    │  │
               │  │ - DDS Waveform & IR    ││ - Quản lý Cầu nối SPI0 │  │
               │  └───────────▲────────────┘└───────────▲────────────┘  │
               │              │   SIO FIFO 300 MHz      │               │
               │              └─────────────────────────┘               │
               └───────────┬──────────────┬─────────────┬───────────────┘
                           │ GPIO 2 (SCK) │ GPIO 3(MOSI)│ GPIO 5 (CS)
                           │              │             │
              BUS SPI 0    │              │             │ ◄── GPIO 6 (ESP_IRQ_IN)
              25 MHz       │              │             │
              FULL-DUPLEX  │ GPIO 4 (MISO)│             │
                           │ ◄────────────┤             │
                           ▼              ▼             ▼
               ┌────────────────────────────────────────────────────────┐
               │            ESP32-C5 (WIRELESS COPROCESSOR)             │
               │    - GPIO 6 (SCK)         - GPIO 7 (MOSI)              │
               │    - GPIO 2 (MISO)        - GPIO 10 (CS)               │
               │    - GPIO 3 (IRQ Handshake Báo Dữ Liệu Mới)            │
               │    - Wi-Fi 6 Dual-Band & SSH Telemetry 1.0s            │
               └────────────────────────────────────────────────────────┘
```

### 1. Bảng Đấu Nối RP2350 $\longleftrightarrow$ ESP32-C5 (Bus SPI 25MHz Song Công 2 Chiều):
| Chân RP2350 | Tín Hiệu RP2350 | Chiều Tín Hiệu | Chân ESP32-C5 | Tín Hiệu ESP32-C5 | Chức Năng Hoạt Động |
| :--- | :--- | :---: | :--- | :--- | :--- |
| **GPIO 2** | `SPI0_SCK` | $\longrightarrow$ | **GPIO 6** | `SPI_SCK` | Xung nhịp Clock 25 MHz |
| **GPIO 3** | `SPI0_TX (MOSI)` | $\longrightarrow$ | **GPIO 7** | `SPI_MOSI` | Gửi lệnh điều khiển, Kill Task, Wi-Fi |
| **GPIO 4** | `SPI0_RX (MISO)` | $\longleftarrow$ | **GPIO 2** | `SPI_MISO` | Nhận Top 10 Tasks, RAM/CPU, IP |
| **GPIO 5** | `SPI0_CSn` | $\longrightarrow$ | **GPIO 10**| `SPI_CS` | Chip Select kích hoạt phiên truyền |
| **GPIO 6** | `ESP_IRQ_IN` | $\longleftarrow$ | **GPIO 3** | `IRQ_NOTIFY` | ESP32 kéo LOW khi có dữ liệu mới |
| **GND** | `GND` | $\longleftrightarrow$ | **GND** | `GND` | Nối chung Mass hệ thống (Bắt buộc) |

### 2. Tuyến Nạp Cứu Hộ & Mạch Nạp Chéo 2 Chiều (Cross-Flashing Pins):
| Tuyến Nạp | Chân Phát | Chiều | Chân Nhận | Chức Năng |
| :--- | :--- | :---: | :--- | :--- |
| **RP2350 Cứu Hộ ESP32** | `GPIO 8 (UART1 TX)` | $\longrightarrow$ | ESP32 `RX0` | Nạp firmware ESP32 qua cổng USB RP2350 |
| | `GPIO 9 (UART1 RX)` | $\longleftarrow$ | ESP32 `TX0` | Phản hồi Handshake Bootloader |
| | `GPIO 20` | $\longrightarrow$ | ESP32 `EN` | Kéo LOW để Reset chip ESP32 |
| | `GPIO 21` | $\longrightarrow$ | ESP32 `GPIO 9` | Kéo LOW để đưa ESP32 vào ROM Bootloader |
| **ESP32 Nạp SWD RP2350** | ESP32 `GPIO 14` | $\longrightarrow$ | RP2350 `SWCLK` | Xung nạp ARM SWD Clock không dây |
| | ESP32 `GPIO 15` | $\longleftrightarrow$ | RP2350 `SWDIO` | Dữ liệu nạp ARM SWD Data 2 chiều |
| | ESP32 `GPIO 11` | $\longrightarrow$ | RP2350 `RUN` | Kéo LOW để Reset & Halt CPU RP2350 |

### 3. Đấu Nối Núm Vặn Vô Cấp (EC11 Incremental Rotary Encoder vào ESP32-C5):
| Chân Núm Vặn EC11 | Tên Tín Hiệu | Chân ESP32-C5 | Chức Năng Hoạt Động |
| :--- | :--- | :--- | :--- |
| **Chân A (CLK)** | `ENCODER_CLK` | **GPIO 4** | Pha A (Ngắt sườn xung đếm góc xoay quadrature) |
| **Chân B (DT)** | `ENCODER_DT` | **GPIO 5** | Pha B (Xác định chiều quay Thuận/Nghịch) |
| **Chân SW (Button)** | `ENCODER_SW` | **GPIO 8** | Nút nhấn tích hợp (Active LOW, kéo trở Pull-up nội) |
| **Chân + (VCC)** | `VCC` | **+3.3V** | Cấp nguồn 3.3V |
| **Chân GND** | `GND` | **GND** | Nối chung Mass hệ thống |

---

## II. ĐẤU NỐI CÁC MODULE CHỨC NĂNG VÀO RP2350

### 1. Trạm Hàn Mũi Goot RX-80HRT (Jack Hàng Không GX12 5-Pin):
| Chân GX12 | Tên Tín Hiệu | Kết Nối Mạch Phần Cứng | Chân RP2350 |
| :---: | :--- | :--- | :--- |
| **Pin 1** | `HEATER +` | Nối nguồn dương **+24V DC (4A - 5A)** | *(Nguồn 24V)* |
| **Pin 2** | `HEATER -` | Nối chân Drain (D) của N-MOSFET `AOD4184` | Lái qua Gate: **GPIO 28 (PWM 50Hz)** |
| **Pin 3** | `TC + (Sensor)` | Ngõ vào dương Op-Amp vi sai `AD8551` (Gain 150x) | Ngõ ra Op-Amp: **GPIO 27 (ADC1)** |
| **Pin 4** | `TC - (GND)` | Nối Mass Analog (AGND) | **GND** |
| **Pin 5** | `VIB_SW` | Chân cảm biến rung gác tay `SW-18020P` | **GPIO 22** (Pull-up nội) |

### 2. Đồng Hồ Vạn Năng Số (DMM - Zero Soldering Plug-and-Play):
| Module Cắm Sẵn | Chân Module | Nối Vào RP2350 | Chức Năng Đo |
| :--- | :--- | :--- | :--- |
| **ADS1115 (16-bit ADC)** | `SDA / SCL` | **GPIO 4 / GPIO 5 (I2C0)** | Đo điện áp DC 0-60V & Kháng trở $\Omega$ |
| **INA226 (Dòng/Công Suất)** | `SDA / SCL` | **GPIO 4 / GPIO 5 (I2C0)** | Đo dòng điện DC 0-10A/20A & Công suất (W) |
| **ZMPT101B (Active AC)** | `OUT Analog` | **GPIO 26 (ADC0)** | Đo điện áp xoay chiều True-RMS 0-250V AC |
| **Còi BEEP Thông Mạch** | `Buzzer In` | **GPIO 29** | Bíp tức thì $< 0.1\text{ ms}$ khi thông mạch |

### 3. Máy Phát Hàm Sóng DDS & Điều Khiển Hồng Ngoại Smart IR:
| Khối Chức Năng | Chân Ngoại Vi | Chân RP2350 | Ghi Chú |
| :--- | :--- | :--- | :--- |
| **R-2R DAC Ladder** | `D0 - D7` (8 điện trở) | **GPIO 8 - 15** | Phát sóng Sin/Tam giác 1Hz - 50kHz |
| **LED Phát Hồng Ngoại** | Anode qua trở 100Ω | **GPIO 22** | Sóng mang 38kHz phát lệnh Điều hòa/TV |
| **Mắt Thu Hồng Ngoại** | Data Out (VS1838B) | **GPIO 23** | Đọc xung micro-giây để học lệnh remote |

---

## III. SƠ ĐỒ PHÂN PHỐI NGUỒN ĐIỆN AN TOÀN (POWER DISTRIBUTION TREE)

```text
                                 ┌────────────────────────┐
                                 │   NGUỒN TỔ ONG 24V 5A  │
                                 └───────────┬────────────┘
                                             │
                      ┌──────────────────────┴──────────────────────┐
                      │                                             │ 24V Trực tiếp
                      ▼                                             ▼
          ┌───────────────────────┐                    ┌────────────────────────┐
          │ MẠCH BUCK DC-DC XL4015│                    │ MŨI HÀN GOOT RX-80HRT  │
          │     (Hạ áp 5V 5A)     │                    │  (Gia nhiệt 24V / 80W) │
          └───────────┬───────────┘                    └────────────────────────┘
                      │
         ┌────────────┼────────────┬────────────┐
         │ 5V         │ 5V         │ 5V         │ 5V
         ▼            ▼            ▼            ▼
   ┌──────────┐ ┌──────────┐ ┌──────────┐ ┌──────────┐
   │ MÀN HÌNH │ │  RP2350  │ │ ESP32-C5 │ │  MODULE  │
   │ DWIN 7"  │ │ (Bo mạch)│ │ (Bo mạch)│ │ ADS1115  │
   └──────────┘ └──────────┘ └──────────┘ └──────────┘
```

> ⚠️ **QUY TẮC AN TOÀN SỐNG CÒN:**
> 1. **Chung Mass (Common Ground):** Toàn bộ dây GND của nguồn 24V, mạch hạ áp 5V, RP2350, ESP32-C5 và DWIN phải được hàn chập chung vào một điểm Mass duy nhất để triệt tiêu dòng rò và sai số đo đạc.
> 2. **Tụ lọc nguồn:** Cắm tụ hóa $1000\ \mu\text{F} / 35\text{V}$ ngay tại cọc nguồn 24V của trạm hàn để tránh hiện tượng sụt áp khi mũi hàn đóng ngắt MOSFET.
