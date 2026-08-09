#pragma once

#include <Arduino.h>
#include "hardware/spi.h"
#include "hardware/gpio.h"
#include <stdint.h>
#include <stdbool.h>

// Định nghĩa chân phần cứng SPI0 Master trên RP2350
#define RP_SPI_INST       spi0
#define RP_SPI_BAUDRATE   25000000 // 25 MHz xung nhịp siêu tốc
#define RP_PIN_SCK        2        // GPIO 2: SPI0_SCK
#define RP_PIN_MOSI       3        // GPIO 3: SPI0_TX (Master Out -> Slave In)
#define RP_PIN_MISO       4        // GPIO 4: SPI0_RX (Master In <- Slave Out)
#define RP_PIN_CS         5        // GPIO 5: SPI0_CSn (Chip Select)
#define RP_PIN_ESP_IRQ    6        // GPIO 6: Chân ngắt nhận tín hiệu từ ESP32-C5

// Mã lệnh giao tiếp SPI giữa 2 chip
enum SPICmd : uint8_t {
    CMD_PING            = 0x01,
    CMD_POLL_TELEMETRY  = 0x02, // Đọc Top 10 Tasks + CPU/RAM từ ESP32
    CMD_KILL_PID        = 0x03, // Lệnh Kill tiến trình PC
    CMD_RESTART_PID     = 0x04, // Lệnh Restart tiến trình PC
    CMD_WIFI_SCAN_REQ   = 0x05, // Yêu cầu quét Wi-Fi
    CMD_WIFI_CONNECT    = 0x06, // Gửi SSID + Password để kết nối
    CMD_WIFI_STATUS     = 0x07  // Trạng thái Wi-Fi từ ESP32
};

// Cấu trúc gói tin Telemetry nhận từ ESP32-C5 (Đồng bộ Top 10 Tasks)
struct ProcessItem {
    uint32_t pid;
    char     name[16];
    uint8_t  cpu_usage_pct; // 0 - 100%
    uint16_t ram_usage_mb;  // Dung lượng RAM MB
};

struct SystemTelemetryPacket {
    uint8_t     total_cpu_pct;
    uint8_t     total_ram_pct;
    uint8_t     wifi_connected; // 1 = Đã kết nối, 0 = Mất mạng
    int8_t      wifi_rssi;
    char        wifi_ssid[24];
    char        ip_addr[16];
    
    // Bổ sung sự kiện Núm vặn EC11
    int8_t      encoder_delta;        // +/- 1 nấc xoay
    uint8_t     encoder_button_event; // 0=None, 1=Click, 2=Double, 3=Hold

    // Bổ sung số đo DMM từ ADS1115 (16-bit) & INA226
    uint16_t    dmm_voltage_x100;     // Điện áp DC x100 (Ví dụ 1205 = 12.05V)
    uint16_t    dmm_current_x100;     // Dòng điện DC x100 (Ví dụ 185 = 1.85A)
    uint16_t    dmm_power_x10;        // Công suất W x10 (Ví dụ 223 = 22.3W)
    uint32_t    dmm_resistance_x10;   // Điện trở Ohm x10

    uint8_t     task_count;     // Số lượng task (Tối đa 10)
    ProcessItem tasks[10];
};

class RP2350SPIBridge {
public:
    RP2350SPIBridge();
    void begin(); // Khởi tạo SPI0 Master trên Core 1

    // Kiểm tra xem ESP32-C5 có dữ liệu mới cần kéo về không
    bool isDataReady();

    // 1. Kéo gói tin Telemetry Top 10 Tasks về từ ESP32-C5 (Full-Duplex 25MHz)
    bool fetchTelemetry(SystemTelemetryPacket* outPacket);

    // 2. Gửi lệnh Kill / Restart tiến trình sang ESP32-C5
    bool sendKillProcess(uint32_t pid);
    bool sendRestartProcess(uint32_t pid);

    // 3. Gửi thông tin Wi-Fi mới để ESP32 kết nối
    bool sendWiFiCredentials(const char* ssid, const char* password);

private:
    void select();
    void deselect();
    uint16_t calculateCRC16(const uint8_t* data, size_t len);

    bool m_initialized;
};

extern RP2350SPIBridge SPIBridge;
