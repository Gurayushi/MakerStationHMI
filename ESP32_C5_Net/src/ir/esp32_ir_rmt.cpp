#include "esp32_ir_rmt.h"

ESP32SmartIRHub ESPIRHub;

ESP32SmartIRHub::ESP32SmartIRHub() : m_initialized(false) {}

void ESP32SmartIRHub::begin() {
    if (m_initialized) return;

    pinMode(ESP32_IR_TX_PIN, OUTPUT);
    digitalWrite(ESP32_IR_TX_PIN, LOW);

    pinMode(ESP32_IR_RX_PIN, INPUT_PULLUP);

    m_initialized = true;
}

void ESP32SmartIRHub::transmitRawCarrier(const uint32_t* timings, uint16_t length) {
    if (!timings || length == 0) return;

    for (uint16_t i = 0; i < length; ++i) {
        uint32_t us = timings[i];
        if (i % 2 == 0) {
            // Phát sóng mang 38kHz (Chu kỳ 26.3us -> 13us HIGH, 13us LOW)
            uint32_t cycles = us / 26;
            for (uint32_t c = 0; c < cycles; ++c) {
                digitalWrite(ESP32_IR_TX_PIN, HIGH);
                delayMicroseconds(12);
                digitalWrite(ESP32_IR_TX_PIN, LOW);
                delayMicroseconds(12);
            }
        } else {
            // Khoảng nghỉ Space
            digitalWrite(ESP32_IR_TX_PIN, LOW);
            delayMicroseconds(us);
        }
    }
    digitalWrite(ESP32_IR_TX_PIN, LOW);
}

void ESP32SmartIRHub::sendACPower(ACBrandC5 brand, bool powerOn, uint8_t tempC) {
    // Khung truyền Daikin / Panasonic / LG
    uint32_t daikin_frame[] = {
        3500, 1750, 450, 450, 450, 1300, 450, 450, 450, 1300, 450, 1300,
        450, 450, 450, 1300, 450, 450, 450, 1300, 450, 450, 450, 1300,
        450, 10000
    };
    transmitRawCarrier(daikin_frame, sizeof(daikin_frame)/sizeof(daikin_frame[0]));
}

void ESP32SmartIRHub::sendTVPower(uint8_t tvBrand) {
    // Mã NEC TV Power chuẩn
    uint32_t nec_tv_power[] = {
        9000, 4500, 562, 562, 562, 1687, 562, 562, 562, 1687, 562, 562,
        562, 1687, 562, 1687, 562, 562, 562, 1687, 562, 562, 562, 1687,
        562, 10000
    };
    transmitRawCarrier(nec_tv_power, sizeof(nec_tv_power)/sizeof(nec_tv_power[0]));
}

bool ESP32SmartIRHub::captureIRSignal(uint32_t* outTimings, uint16_t* outLen, uint32_t timeoutMs) {
    uint32_t startWait = millis();
    while (digitalRead(ESP32_IR_RX_PIN) == HIGH) {
        if (millis() - startWait > timeoutMs) return false;
    }

    uint16_t idx = 0;
    uint32_t lastTime = micros();
    bool currentState = LOW;

    while (idx < 256) {
        bool state = digitalRead(ESP32_IR_RX_PIN);
        uint32_t now = micros();

        if (state != currentState) {
            outTimings[idx++] = now - lastTime;
            lastTime = now;
            currentState = state;
        }

        if (now - lastTime > 40000) { // Quá 40ms không đổi trạng thái
            outTimings[idx++] = 40000;
            break;
        }
    }

    *outLen = idx;
    return (idx > 4);
}

void ESP32SmartIRHub::replaySignal(const uint32_t* timings, uint16_t len) {
    transmitRawCarrier(timings, len);
}
