#pragma once

#include <Arduino.h>
#include "makerstation_protocol.h"

#define ENCODER_PIN_CLK   4   // Pha A
#define ENCODER_PIN_DT    5   // Pha B
// Nút nhấn trên GPIO28 = chân strapping BOOT (pull-up nội lúc reset). Giữ núm trong lúc reset
// sẽ vào chế độ nạp firmware: núm kiêm luôn nút BOOT.
#define ENCODER_PIN_SW    28

class ESP32RotaryEncoder {
public:
    void begin();
    void loop();

    // Số nấc cộng dồn từ lúc khởi động (1 nấc = 4 sườn xung)
    int16_t detents() const;
    // Sự kiện nút: lấy và xóa. Trả về MS_BTN_NONE nếu không có.
    MsButtonEvent takeButtonEvent();

    void handleInterrupt();

private:
    volatile int32_t m_edges = 0;
    volatile uint8_t m_lastAB = 0;

    bool     m_btnDown = false;
    uint32_t m_btnChangeAt = 0;
    uint32_t m_pressAt = 0;
    uint32_t m_releaseAt = 0;
    bool     m_holdFired = false;
    uint8_t  m_clicks = 0;
    MsButtonEvent m_event = MS_BTN_NONE;
};

extern ESP32RotaryEncoder KnobEncoder;
