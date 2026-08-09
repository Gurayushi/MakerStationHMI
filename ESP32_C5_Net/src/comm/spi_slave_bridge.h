#pragma once

#include <Arduino.h>
#include <driver/spi_slave.h>
#include <stdint.h>
#include <stdbool.h>
#include "../encoder/rotary_encoder.h"

// Định nghĩa chân SPI Slave trên ESP32-C5
#define C5_PIN_SCK        6   // Nối sang GPIO 2 của RP2350
#define C5_PIN_MOSI       7   // Nối sang GPIO 3 của RP2350
#define C5_PIN_MISO       2   // Nối sang GPIO 4 của RP2350
#define C5_PIN_CS         10  // Nối sang GPIO 5 của RP2350
#define C5_PIN_IRQ_NOTIFY 3   // Nối sang GPIO 6 của RP2350 (Kéo LOW để báo dữ liệu)

// Cấu trúc gói tin Telemetry chia sẻ đồng bộ
struct ProcessItem {
    uint32_t pid;
    char     name[16];
    uint8_t  cpu_usage_pct;
    uint16_t ram_usage_mb;
};

struct SystemTelemetryPacket {
    uint8_t     total_cpu_pct;
    uint8_t     total_ram_pct;
    uint8_t     wifi_connected;
    int8_t      wifi_rssi;
    char        wifi_ssid[24];
    char        ip_addr[16];
    
    // Bổ sung sự kiện Núm vặn EC11
    int8_t      encoder_delta;        // +/- 1 nấc xoay
    uint8_t     encoder_button_event; // 0=None, 1=Click, 2=Double, 3=Hold

    uint8_t     task_count;
    ProcessItem tasks[10];
};

class ESP32C5SPISlave {
public:
    ESP32C5SPISlave();
    void begin();
    void loop();

    void updateTelemetry(const SystemTelemetryPacket& packet);
    void notifyRP2350();

private:
    void processReceivedCommand(const uint8_t* rx_buffer, size_t len);

    SystemTelemetryPacket m_cachedTelemetry;
    bool m_hasNewData;
    bool m_initialized;
};

extern ESP32C5SPISlave SPISlaveBridge;
