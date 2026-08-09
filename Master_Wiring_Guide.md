# MakerStation HMI: Cẩm Nang Đấu Nối Phần Cứng Toàn Diện (Master Wiring Guide)

Tài liệu này hướng dẫn chi tiết sơ đồ chân, đường truyền bus tốc độ cao và cách đấu nối dây thực tế giữa tất cả các linh kiện, vi điều khiển và module trong trạm **MakerStation HMI**, tối ưu hóa toàn diện cho **dải chân song song ADC & DAC 12 - 16 bit** trên RP2350.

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
               │  │ CORE 0: HIGH-SPEED LAB ││ CORE 1: HMI & SOLDERING│  │
               │  │ - ADC Bus 12-16 bit DMA││ - DWIN 60 FPS Render   │  │
               │  │ - DAC Bus 12-16 bit DDS││ - Trạm hàn Goot PID    │  │
               │  │ - 0.1ms Fast Buzzer    ││ - Quản lý Cầu nối SPI0 │  │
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
               │            ESP32-C5 (SENSOR & WIRELESS HUB)            │
               │    - GPIO 6 (SCK)         - GPIO 7 (MOSI)              │
               │    - GPIO 2 (MISO)        - GPIO 10 (CS)               │
               │    - GPIO 3 (IRQ Handshake Báo Dữ Liệu Mới)            │
               │    - I2C Sensor Hub: GPIO 0 (SDA) & GPIO 1 (SCL)       │
               │    - Smart IR: GPIO 9 (TX 38kHz) & GPIO 11 (RX)        │
               │    - Rotary Encoder EC11: GPIO 4, 5, 8                 │
               │    - Wi-Fi 6 Dual-Band & SSH Telemetry 1.0s            │
               └────────────────────────────────────────────────────────┘
```

### 1. Bảng Đấu Nối RP2350 $\longleftrightarrow$ ESP32-C5 (Bus SPI 25MHz Song Công 2 Chiều):
| Chân RP2350 | Tín Hiệu RP2350 | Chiều Tín Hiệu | Chân ESP32-C5 | Tín Hiệu ESP32-C5 | Chức Năng Hoạt Động |
| :--- | :--- | :---: | :--- | :--- | :--- |
| **GPIO 2** | `SPI0_SCK` | $\longrightarrow$ | **GPIO 6** | `SPI_SCK` | Xung nhịp Clock 25 MHz |
| **GPIO 3** | `SPI0_TX (MOSI)` | $\longrightarrow$ | **GPIO 7** | `SPI_MOSI` | Gửi lệnh điều khiển, Kill Task, Wi-Fi |
| **GPIO 4** | `SPI0_RX (MISO)` | $\longleftarrow$ | **GPIO 2** | `SPI_MISO` | Nhận Top 10 Tasks, Số đo DMM, RAM/CPU |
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

---

## II. ĐẤU NỐI CÁC MODULE CHỨC NĂNG VÀO RP2350 (CHUYÊN TÂM ADC & DAC)

### 1. Dải Bus Song Song DAC (GPIO 8 - 15) & ADC (GPIO 16 - 23):
| Dải Chân RP2350 | Chức Năng | Kết Nối Ngoại Vi | Khả Năng Mở Rộng |
| :--- | :--- | :--- | :--- |
| **GPIO 8 - 15** | **Bus DAC Song Song** | Mạng điện trở R-2R Ladder 8-bit hoặc Chip DAC ngoài | Hỗ trợ DAC 12-bit / 16-bit tốc độ cao |
| **GPIO 16 - 23**| **Bus ADC Song Song** | Bus dữ liệu D0 - D7 của Chip ADC AD9288 / LTC2208 | Hỗ trợ ADC 12-bit / 16-bit (AD9226/LTC) |
| **GPIO 24** | **ADC Master Clock** | Cấp xung Clock lấy mẫu 100 MHz cho chip ADC | Xung Clock cực sạch do PIO sinh ra |

### 2. Trạm Hàn Mũi Goot RX-80HRT & Đo Lường AC / BEEP:
| Chân RP2350 | Tín Hiệu | Kết Nối Mạch Phần Cứng | Chức Năng |
| :--- | :--- | :--- | :--- |
| **GPIO 28** | `GOOT_PWM_OUT` | Lái Gate N-MOSFET `AOD4184` (PWM 50Hz) | Điều khiển nhiệt độ mũi hàn |
| **GPIO 27 (ADC1)**| `GOOT_TC_IN` | Ngõ ra Op-Amp vi sai `AD8551` (Gain 150x) | Đọc can nhiệt mũi hàn chính xác $\pm 1^\circ\text{C}$ |
| **GPIO 26 (ADC0)**| `AC_VOLT_IN` | Ngõ ra Analog biến áp cách ly `ZMPT101B` | Đo điện áp 220V AC True-RMS |
| **GPIO 29** | `BUZZER_OUT` | Lái Transistor kích còi chip Buzzer 5V | **BÍP thông mạch tức thì $< 0.1\text{ ms}$** |

---

## III. ĐẤU NỐI CÁC CẢM BIẾN & NGOẠI VI VÀO ESP32-C5

### 1. Bus I2C Cảm Biến Đo Lường DMM (GPIO 0 SDA & GPIO 1 SCL):
| Module Cảm Biến | Chân Module | Chân ESP32-C5 | Chức Năng Đo |
| :--- | :--- | :--- | :--- |
| **ADS1115 (16-bit ADC)** | `SDA / SCL` | **GPIO 0 / GPIO 1** | Đo điện áp DC 0-60V & Kháng trở $\Omega$ |
| **INA226 (Dòng/Công Suất)** | `SDA / SCL` | **GPIO 0 / GPIO 1** | Đo dòng điện DC 0-20A & Công suất W |

### 2. Bộ Thu & Phát Hồng Ngoại Smart IR (Khối Phần Cứng RMT):
| Linh Kiện IR | Chân Linh Kiện | Chân ESP32-C5 | Chức Năng |
| :--- | :--- | :--- | :--- |
| **LED Phát Hồng Ngoại** | Anode qua trở 100Ω | **GPIO 9** | Khối RMT băm sóng mang 38kHz chuẩn tuyệt đối |
| **Mắt Thu Hồng Ngoại** | Data Out (VS1838B) | **GPIO 11** | Bắt mã xung micro-giây phục vụ học lệnh remote |

### 3. Núm Vặn Vô Cấp (EC11 Incremental Rotary Encoder):
| Chân Núm Vặn EC11 | Tên Tín Hiệu | Chân ESP32-C5 | Chức Năng Hoạt Động |
| :--- | :--- | :--- | :--- |
| **Chân A (CLK)** | `ENCODER_CLK` | **GPIO 4** | Pha A (Ngắt sườn xung đếm góc xoay quadrature) |
| **Chân B (DT)** | `ENCODER_DT` | **GPIO 5** | Pha B (Xác định chiều quay Thuận/Nghịch) |
| **Chân SW (Button)** | `ENCODER_SW` | **GPIO 8** | Nút nhấn tích hợp (Active LOW, kéo trở Pull-up nội) |
| **Chân + (VCC)** | `VCC` | **+3.3V** | Cấp nguồn 3.3V |
| **Chân GND** | `GND` | **GND** | Nối chung Mass hệ thống |

---

## IV. SƠ ĐỒ PHÂN PHỐI NGUỒN ĐIỆN AN TOÀN (POWER DISTRIBUTION TREE)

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
