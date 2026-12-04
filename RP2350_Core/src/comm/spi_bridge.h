#pragma once

#include <Arduino.h>
#include "makerstation_protocol.h"

// SPI0 master trên RP2350 (board Pico 2) nối sang ESP32-C5
#define RP_PIN_SCK   2
#define RP_PIN_MOSI  3
#define RP_PIN_MISO  4
#define RP_PIN_CS    5

class RP2350SPIBridge {
public:
    void begin();
    // Một lượt full-duplex: gửi lệnh (MS_CMD_POLL nếu không có), nhận telemetry.
    // Trả về true khi telemetry nhận được đúng CRC (khi đó *out được cập nhật).
    bool exchange(uint8_t cmd, const void* payload, size_t len, MsTelemetry* out);
};

extern RP2350SPIBridge SPIBridge;
