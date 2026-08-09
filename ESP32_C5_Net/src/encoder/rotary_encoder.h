#pragma once

#include <Arduino.h>
#include <stdint.h>
#include <stdbool.h>

// Định nghĩa chân phần cứng Rotary Encoder EC11 trên ESP32-C5
#define ENCODER_PIN_CLK   4   // Pha A (Clock)
#define ENCODER_PIN_DT    5   // Pha B (Data Direction)
#define ENCODER_PIN_SW    8   // Nút nhấn tích hợp (Active LOW)

enum class EncoderEventType : uint8_t {
    NONE = 0,
    ROTATE_CW,      // Xoay thuận chiều kim đồng hồ (+1 nấc)
    ROTATE_CCW,     // Xoay ngược chiều kim đồng hồ (-1 nấc)
    BUTTON_CLICK,   // Nhấn nhanh nút
    BUTTON_DOUBLE,  // Nhấn đúp nút
    BUTTON_HOLD     // Nhấn giữ nút (>600ms)
};

struct EncoderEvent {
    EncoderEventType type;
    int16_t          delta; // Số nấc xoay (+1 hoặc -1)
};

class ESP32RotaryEncoder {
public:
    ESP32RotaryEncoder();
    void begin();
    void loop();

    // Kiểm tra và lấy sự kiện xoay/nhấn mới nhất
    bool getEvent(EncoderEvent* outEvent);

    // Xử lý ngắt nội bộ
    void handleInterrupt();

private:
    volatile int16_t m_encoderCount;
    volatile uint8_t m_lastState;

    bool m_btnLastState;
    uint32_t m_btnPressTime;
    uint32_t m_btnReleaseTime;
    bool m_btnHoldTriggered;
    uint8_t m_clickCount;

    EncoderEventType m_pendingEventType;
    int16_t m_pendingDelta;
};

extern ESP32RotaryEncoder KnobEncoder;
