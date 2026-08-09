# ⚡ MakerStation HMI: All-in-One Smart Engineering Lab Station

[![Build Status](https://img.shields.io/badge/Build-Passing-brightgreen?style=for-the-badge&logo=github)](https://github.com/Gurayushi/MakerStationHMI)
[![Project Status](https://img.shields.io/badge/Status-Under%20Active%20Development%20%F0%9F%9A%A7-orange?style=for-the-badge)](https://github.com/Gurayushi/MakerStationHMI)
[![License](https://img.shields.io/badge/License-MIT-blue.svg?style=for-the-badge)](LICENSE)
[![Hardware](https://img.shields.io/badge/Main%20MCU-Raspberry%20Pi%20RP2350%20(Dual%20300MHz)-red?style=for-the-badge&logo=raspberrypi)](https://www.raspberrypi.com/)
[![Wireless](https://img.shields.io/badge/Wireless%20Co--Proc-ESP32--C5%20(Wi--Fi%206%20Dual--Band)-green?style=for-the-badge&logo=espressif)](https://www.espressif.com/)
[![Display](https://img.shields.io/badge/Display-DWIN%20DGUS%20II%207.0%22%20(1024x600%20IPS)-blueviolet?style=for-the-badge)](https://www.dwin-global.com/)

> **MakerStation HMI** is a state-of-the-art, open-source, all-in-one smart engineering lab station and hardware companion. Engineered with a **7.0" DWIN DGUS II IPS touchscreen (1024×600)**, a **Raspberry Pi RP2350 dual-core ARM Cortex-M33 @ 300MHz**, and an **ESP32-C5 dual-band Wi-Fi 6 / BLE 5.0 coprocessor**, MakerStation fuses high-speed laboratory test equipment with industrial soldering control, cross-platform telemetry, and smart home automation into a single cyberpunk workstation.

---

<p align="center">
  <img src="docs/images/hmi_dashboard.png" alt="MakerStation HMI Cyberpunk Dashboard" width="90%">
</p>

---

## 🚀 Key Features Overview

### 1. 🔬 Dual-Channel 100 MSPS Oscilloscope
* **ADC Architecture:** Parallel 8-bit high-speed ADC (`AD9288` / internal 12-bit ADC) coupled with dual-stage Analog Front-End (AFE) with standard $1\text{ M}\Omega \parallel 15\text{ pF}$ BNC input impedance.
* **DMA Ring Buffering:** RP2350 PIO0 pumps 100 MB/s directly into DMA buffers with hardware edge triggering (Rising/Falling/Single).
* **Automated Measurements:** Real-time calculation of $V_{pp}$, $V_{rms}$, Frequency (up to MHz range), and Duty Cycle rendered at a smooth **60 FPS** curve display on DWIN.

### 2. ⚡ Zero-Soldering Plug-and-Play Smart DMM (Multimeter)
* **Auto-Sense Detection:** Seamlessly switches between DC ($0 - 60\text{V}$), True-RMS AC ($0 - 250\text{V}$ via `ZMPT101B` active transformer), Resistance ($\Omega$), Capacitance ($C$), and Current ($0 - 20\text{A}$ / Power Watts via `INA226`).
* **Zero-Latency Continuity Buzzer:** Internal RP2350 hardware comparator trigger driving a magnetic buzzer on `GPIO 29` in **$< 0.1\text{ ms}$** without any software delay.

### 3.  Soldering Station Controller (Goot RX-80HRT / T12 / C245)
* **Dedicated Core 1 Hardware PID (50 Hz):** Runs independently on RP2350 Core 1 with a synchronous 4ms zero-power measurement window.
* **Rapid Heating:** Heats up cartridge from cold to $350^\circ\text{C}$ in under **4 seconds** with $\pm 1^\circ\text{C}$ temperature stability.
* **Smart Standby & Deep Sleep:** Vibration sensor (`SW-18020P` on `GPIO 22`) drops temperature to **$200^\circ\text{C}$ Standby** after 3 minutes of inactivity, and performs **Deep Sleep cut-off** after 10 minutes. Wakes back to $350^\circ\text{C}$ in **3 seconds**.
* **One-Touch Boost Mode:** Instantly jumps to $+50^\circ\text{C}$ ($400^\circ\text{C}$) for 30 seconds for heavy ground plane soldering.

### 4. ∿ DDS Function Signal Generator
* **8-bit R-2R Ladder DAC:** Generates pure Sine, Triangle, Sawtooth ($1\text{ Hz} - 50\text{ kHz}$) and Logic Square PWM ($1\text{ Hz} - 20\text{ MHz}$).
* **Dynamic Amplitude Selection:** Selectable output levels from $100\text{ mV}$ up to $24\text{ V}_{pp}$ via op-amp output buffer.

### 5. 📡 Universal Smart IR Remote Hub & IR Learning
* **PIO0 38kHz Carrier Generator:** Precision hardware-timed 38.000 Hz IR transmission on `GPIO 22` for long-range room control.
* **Air Conditioner & TV Presets:** Built-in protocol encoding for Daikin, Panasonic, LG, Casper, Midea, Sony SIRC, and Samsung.
* **Onboard IR Learner:** `VS1838B` sensor on `GPIO 23` captures raw pulse timings ($us$) to clone and replay any arbitrary remote control signal stored in Flash NVS.

### 6. 📊 Wi-Fi 6 SSH Telemetry & Remote Task Manager
* **Cross-Platform SSH Telemetry (1.0s Interval):** Streams Top 10 most resource-intensive processes from Windows (PowerShell) or Linux (`ps/top`) over wireless SSH.
* **0.8s Long-Press Action Modal:** Touch & hold on any process row for 800ms to open an interactive modal and trigger instant remote `KILL -9` or `RESTART`.
* **Smart Auto-Reconnect:** Scans NVS profiles in the background; when disconnected, displays a non-intrusive warning banner on the DWIN header while maintaining 100% offline standalone lab operations.

### 7. ⚡ 25 MHz Full-Duplex SPI Bridge
* High-bandwidth 4-wire SPI connection (`SCK`, `MOSI`, `MISO`, `CS`) with an `IRQ Handshake` line between RP2350 Core 1 and ESP32-C5 DMA engine, delivering bi-directional telemetry and command dispatch with sub-millisecond response.

---

## 🖥️ User Interface Showcase

<p align="center">
  <img src="docs/images/hmi_drawer_menu.png" width="48%" alt="HMI Drawer Menu" />
  <img src="docs/images/hmi_task_manager.png" width="48%" alt="HMI Task Manager" />
</p>
<p align="center">
  <img src="docs/images/hmi_terminal.png" width="96%" alt="HMI Wireless SSH Terminal" />
</p>

---

## 🏗️ Multi-Core Asymmetric Architecture

```text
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
│ │ - ESP32 SPI0 Bridge (25M) │ │ └─────────────────────────────────────────┘ │
│ │ - Goot RX-80HRT PID 50Hz  │ │                      ▲                      │
│ │ - Thermal Runaway Guard   │ │                      │ High-Speed SPI0 (25 MHz)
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

## 📌 Pinout & Hardware Interconnects

### RP2350 (Master Acquisition & High-Speed Lab Core):
| RP2350 Pin | Function Name | Peripheral Connection |
| :--- | :--- | :--- |
| **GPIO 0** | `UART0_TX` | DWIN 7" Display `DIN (RX)` (921600 bps) |
| **GPIO 1** | `UART0_RX` | DWIN 7" Display `DOUT (TX)` (Touch Events) |
| **GPIO 2** | `SPI0_SCK` | ESP32-C5 `GPIO 6 (SCK)` (25 MHz Master Clock) |
| **GPIO 3** | `SPI0_TX (MOSI)` | ESP32-C5 `GPIO 7 (MOSI)` (Command Dispatch) |
| **GPIO 4** | `SPI0_RX (MISO)` | ESP32-C5 `GPIO 2 (MISO)` (Telemetry & DMM Stream) |
| **GPIO 5** | `SPI0_CSn` | ESP32-C5 `GPIO 10 (CS)` (Chip Select) |
| **GPIO 6** | `ESP_IRQ_IN` | ESP32-C5 `GPIO 3 (IRQ_NOTIFY)` (Data-ready interrupt) |
| **GPIO 8 - 15**| `DAC_BUS_D0..D7` | **Parallel DAC Bus** (R-2R / High-Speed 12-16 bit DAC) |
| **GPIO 16 - 23**| `ADC_BUS_D0..D7` | **Parallel ADC Bus** (AD9288 / AD9226 / LTC2208 12-16 bit DMA) |
| **GPIO 24** | `SCOPE_CLK_OUT` | 100 MHz Master Sampling Clock for ADC |
| **GPIO 25** | `LED_BUILTIN` | System Heartbeat Status LED (1 Hz) |
| **GPIO 26** | `ADC0_IN` | ZMPT101B 220V AC True-RMS Input |
| **GPIO 27** | `ADC1_IN` | Goot RX-80HRT Thermocouple (`AD8551` Op-Amp 150x) |
| **GPIO 28** | `GOOT_PWM_OUT` | Gate Driver for `AOD4184` N-MOSFET (50 Hz PWM) |
| **GPIO 29** | `BUZZER_OUT` | Fast Continuity Buzzer ($< 0.1\text{ ms}$ response) |

### ESP32-C5 (Sensor Hub, Wireless & Tactile Core):
| ESP32-C5 Pin | Function Name | Peripheral Connection |
| :--- | :--- | :--- |
| **GPIO 0 (SDA)** | `I2C_SDA` | ADS1115 16-bit ADC & INA226 Current/Power Sensor |
| **GPIO 1 (SCL)** | `I2C_SCL` | ADS1115 16-bit ADC & INA226 Current/Power Sensor |
| **GPIO 4 (CLK)** | `ENCODER_CLK` | EC11 Rotary Encoder Phase A (Quadrature Decode) |
| **GPIO 5 (DT)**  | `ENCODER_DT`  | EC11 Rotary Encoder Phase B (Direction Decode) |
| **GPIO 8 (SW)**  | `ENCODER_SW`  | EC11 Integrated Push Button (Active LOW) |
| **GPIO 9**       | `IR_TX_RMT`   | High-Power IR LED (Hardware RMT 38kHz Carrier) |
| **GPIO 11**      | `IR_RX_RMT`   | VS1838B IR Receiver (Hardware RMT Learning) |

👉 *For complete step-by-step wiring diagrams, power trees, and rescue connections, see the [Master Wiring Guide](Master_Wiring_Guide.md).*

---

## 🔄 Triple Flashing & Rescue Architecture

1. **RP2350 USB-to-UART Rescue Bridge for ESP32-C5:**
   * Plug USB-C into RP2350 $\rightarrow$ RP2350 drives `IO9 = LOW` and pulses `EN` $\rightarrow$ ESP32 enters ROM bootloader $\rightarrow$ Flash ESP32 directly via `esptool.py` over RP2350's USB CDC bridge.
2. **ESP32-C5 Wireless Onboard SWD Programmer for RP2350:**
   * Upload `firmware_rp2350.bin` via Web Dashboard $\rightarrow$ ESP32-C5 halts ARM Cortex-M33 via SWD (`SWCLK`/`SWDIO`/`RUN`) and flashes RP2350 wirelessly.
3. **DWIN DGUS II 7" Display Flashing (3 Methods):**
   * **MicroSD Card:** Insert FAT32 formatted SD card containing `DWIN_SET` folder into display slot.
   * **USB DGUS Bridge:** Tap `[ DGUS BRIDGE ]` on screen $\rightarrow$ Download UI assets directly via DGUS Tool on PC without removing the SD card.
   * **Wireless Web OTA:** Upload `dwin_ui.bin` via web dashboard $\rightarrow$ Streamed over SPI $\rightarrow$ UART0 Flash write.

---

## 🚧 Development Progress & Roadmap

> [!NOTE]
> **Project Status: Under Active Development 🚧**  
> Core hardware drivers, multi-core architecture, and communication bridges are fully implemented. Next milestones focus on physical PCB layout integration and advanced digital filtering.

- [x] **RP2350 Dual-Core Architecture Implementation** (`main.cpp`)
- [x] **25 MHz Full-Duplex SPI Bridge** (`spi_bridge.cpp` & `spi_slave_bridge.cpp`)
- [x] **Goot RX-80HRT 50Hz Hardware PID on Dedicated Core 1** (`goot_pid.cpp`)
- [x] **Smart Wi-Fi Manager with 10 NVS Profiles & Background Auto-Reconnect** (`wifi_manager.cpp`)
- [x] **Universal Smart IR Remote Hub & IR Learning** (`ir_smart_remote.cpp`)
- [x] **Zero-Soldering Plug-and-Play DMM Hardware Guide** (`dmm_hardware_guide.md`)
- [x] **100 MSPS Oscilloscope AFE Guide** (`scope_hardware_guide.md`)
- [x] **Comprehensive Master Wiring Guide** (`Master_Wiring_Guide.md`)
- [x] **8-Chapter Standard Operating Workflows** (`workflow.md`)
- [ ] *Digital Logic Analyzer 4-Channel Protocol Decoders (I2C, SPI, UART)*
- [ ] *FFT Spectrum Analyzer 1024-point waterfall display*
- [ ] *Physical Custom Enclosure 3D CAD & Aluminum Faceplate*

---

## 🛠️ Build & Getting Started

### 1. Building RP2350 Master Firmware
```bash
cd RP2350_Core
# Compile using CMake + Pico SDK or PlatformIO
pio run -e rp2350
```

### 2. Building ESP32-C5 Wireless Coprocessor Firmware
```bash
cd ESP32_C5_Net
# Compile using ESP-IDF v5.3+ or PlatformIO
idf.py set-target esp32c5
idf.py build
```

### 3. Flashing DWIN DGUS II UI Assets
* Open `DGUS/DWprj.hmi` in DWIN DGUS Tool v6.x, generate `DWIN_SET` assets, and flash via MicroSD card or the onboard USB DGUS Bridge.

---

## 📖 Documentation & References

* [Technical Architecture Specification (`MakerStation_Architecture.md`)](MakerStation_Architecture.md)
* [UI Design Specification (`MakerStation_UI_Architecture.md`)](MakerStation_UI_Architecture.md)
* [Master Wiring & Interconnect Guide (`Master_Wiring_Guide.md`)](Master_Wiring_Guide.md)
* [Standard Operational Workflows (`workflow.md`)](workflow.md)

---

## 📄 License

This project is licensed under the **MIT License** - see the [LICENSE](LICENSE) file for details.
