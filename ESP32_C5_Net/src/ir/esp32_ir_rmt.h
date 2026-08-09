#pragma once

#include <Arduino.h>
#include <stdint.h>
#include <stdbool.h>

// Định nghĩa chân Hồng ngoại trên ESP32-C5
#define ESP32_IR_TX_PIN   9   // LED phát hồng ngoại băm xung 38kHz (RMT TX)
#define ESP32_IR_RX_PIN   11  // Mắt thu hồng ngoại VS1838B (RMT RX)

enum class ACBrandC5 {
    DAIKIN,
    PANASONIC,
    LG,
    CASPER,
    MIDEA
};

class ESP32SmartIRHub {
public:
    ESP32SmartIRHub();
    void begin();

    // 1. Điều khiển Điều hòa & Tivi bằng khối phần cứng RMT 38kHz
    void sendACPower(ACBrandC5 brand, bool powerOn, uint8_t tempC = 24);
    void sendTVPower(uint8_t tvBrand);

    // 2. Chế độ Học Lệnh qua mắt thu VS1838B (RMT RX)
    bool captureIRSignal(uint32_t* outTimings, uint16_t* outLen, uint32_t timeoutMs = 8000);
    void replaySignal(const uint32_t* timings, uint16_t len);

private:
    void transmitRawCarrier(const uint32_t* timings, uint16_t length);
    bool m_initialized;
};

extern ESP32SmartIRHub ESPIRHub;
