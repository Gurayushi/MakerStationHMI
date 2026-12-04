# MakerStation HMI

[![Project Status](https://img.shields.io/badge/Status-Under%20Active%20Development%20%F0%9F%9A%A7-orange?style=for-the-badge)](https://github.com/Gurayushi/MakerStationHMI)
[![Main MCU](https://img.shields.io/badge/Main%20MCU-RP2350%20(Pico%202)-red?style=for-the-badge&logo=raspberrypi)](https://www.raspberrypi.com/)
[![Coprocessor](https://img.shields.io/badge/Coprocessor-ESP32--C5-green?style=for-the-badge&logo=espressif)](https://www.espressif.com/)
[![Display](https://img.shields.io/badge/Display-DWIN%20DGUS%20II%207.0%22-blueviolet?style=for-the-badge)](https://www.dwin-global.com/)

An electronics bench station: a **7" DWIN DGUS II touchscreen (1024×600)**, a **Raspberry Pi Pico 2 (RP2350, dual Cortex-M33 @ 150 MHz)** and an **ESP32-C5 (Wi-Fi 6, single-core RISC-V @ 240 MHz)**. Goal: soldering station, multimeter, oscilloscope, signal generator and PC companion in one box.

> **Status:** the soldering station, DC voltmeter, continuity test and environment sensor work in firmware. The rest is planned. See the table below. Nothing has been tested on real hardware yet.

<p align="center">
  <img src="docs/images/hmi_dashboard.png" alt="Dashboard design" width="90%">
</p>

*Screenshots are UI design renders, not photos of running firmware.*

---

## What works today

| Feature | Runs on | State |
| :--- | :--- | :--- |
| **Goot RX-80HRT soldering station**: MAX31855 thermocouple, PID, standby/sleep via vibration sensor, 30 s boost, EC11 knob + touch presets | ESP32-C5 | ✅ Firmware + host tests. PID not yet tuned on a real tip |
| Heater safety: hardware-timer shut-off, task watchdog, latched faults (sensor, > 480 °C, no temperature rise) | ESP32-C5 | ✅ |
| DC voltage 0–60 V (ADS1115 + 1:20 divider) | ESP32-C5 | ✅ |
| Continuity (LM393 module) | RP2350 GP27 | ✅ text only, no buzzer yet |
| Room temperature / humidity (SHT31) | ESP32-C5 | ✅ |
| DC current / power (INA226, 5 mΩ shunt, ~16 A) | ESP32-C5 | ⚠️ measured, not shown on screen yet |
| Wi-Fi auto-reconnect (10 saved networks, background scan) | ESP32-C5 | ⚠️ no UI to add a network yet |
| IR learn / replay (RMT, 38 kHz) | ESP32-C5 | ⚠️ driver only, no UI, not saved |
| Oscilloscope (1 channel, 8 bit on Pico 2) | RP2350 | ❌ pins reserved |
| DDS signal generator (8-bit R-2R) | RP2350 | ❌ pins reserved |
| AC voltage (ZMPT101B), resistance, capacitance | RP2350 | ❌ |
| PC task manager / SSH terminal | ESP32-C5 | ❌ no SSH client |
| USB HID macro deck, web dashboard, OTA | — | ❌ |

---

## Architecture

```text
┌──────────────────────────────┐   SPI 10 MHz, polled every 50 ms   ┌──────────────────────────────┐
│ RP2350 (Pico 2), SPI master  │ ─────────────────────────────────► │ ESP32-C5, SPI slave          │
│  Core 1: DWIN UI + SPI       │ ◄───────────────────────────────── │  Soldering station (PID)     │
│  Core 0: reserved for scope  │   command ↔ telemetry, CRC16       │  I2C sensors, EC11 knob, IR  │
│          and DDS             │                                    │  Wi-Fi                       │
└──────────────┬───────────────┘                                    └──────────────────────────────┘
               │ UART0 921600
               ▼
        DWIN DGUS II 7"
```

The protocol lives in one header shared by both firmwares: [`shared/makerstation_protocol.h`](shared/makerstation_protocol.h).

---

## Pinout

### RP2350 (Pico 2)
| Pin | Function |
| :--- | :--- |
| GP0 / GP1 | UART0 TX / RX → DWIN RX / TX (921600) |
| GP2 / GP3 / GP4 / GP5 | SPI0 SCK / MOSI / MISO / CS → ESP32-C5 IO6 / IO7 / IO2 / IO10 |
| GP6–GP13 | DAC bus (reserved) |
| GP14–GP21, GP22 | Scope ADC data, sample clock (reserved) |
| GP26 | ZMPT101B AC voltage (reserved) |
| GP27 | LM393 continuity output |
| GP28 | Continuity buzzer (reserved) |

### ESP32-C5
| Pin | Function |
| :--- | :--- |
| IO0 / IO1 | I2C SDA / SCL: ADS1115, INA226, SHT31 |
| IO2, IO6, IO7, IO10 | SPI slave → RP2350 |
| IO3 | Vibration sensor in the iron handle |
| IO4 / IO5 / IO28 | EC11 A / B / push button (IO28 is also BOOT) |
| IO8 / IO9 | IR receiver / IR LED |
| IO23 | Heater MOSFET input (10 kΩ pulldown required) |
| IO24 / IO25 / IO26 | MAX31855 SCK / SO / CS |

Full wiring and power: [Master_Wiring_Guide.md](Master_Wiring_Guide.md).

---

## Build

Both projects use PlatformIO.

```bash
cd RP2350_Core && pio run            # add -t upload to flash (hold BOOTSEL when plugging in)
cd ESP32_C5_Net && pio run           # add -t upload to flash
```

Host tests for the soldering logic and the DWIN parser (any C++ compiler):

```bash
c++ -I shared -I ESP32_C5_Net/src -I RP2350_Core/src/ui tests/test_host.cpp \
    ESP32_C5_Net/src/soldering/solder_logic.cpp RP2350_Core/src/ui/dwin_hmi.c -o test_host && ./test_host
```

DWIN UI: open `DGUS/DWprj.hmi` in DGUS Tool, copy `DWIN_SET` to a FAT32 microSD card and power the display with it inserted.

---

## Documentation

* [Architecture](MakerStation_Architecture.md)
* [UI design specification](MakerStation_UI_Architecture.md) (target design, mostly not implemented)
* [Wiring guide](Master_Wiring_Guide.md)
* [Operating workflows](workflow.md)
* [Soldering station hardware](ESP32_C5_Net/src/soldering/soldering_hardware_guide.md)
* [Multimeter hardware](RP2350_Core/src/dmm/dmm_hardware_guide.md)
* [Oscilloscope plan](RP2350_Core/src/scope/scope_hardware_guide.md)
