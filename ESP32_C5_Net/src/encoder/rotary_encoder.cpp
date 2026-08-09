#include "rotary_encoder.h"

ESP32RotaryEncoder KnobEncoder;

// Bảng chuyển đổi trạng thái xám (Gray code state table) chống dội xung
static const int8_t KNOB_ROTARY_TABLE[] = {
    0, -1,  1,  0,
    1,  0,  0, -1,
   -1,  0,  0,  1,
    0,  1, -1,  0
};

static void IRAM_ATTR encoder_isr_handler() {
    KnobEncoder.handleInterrupt();
}

ESP32RotaryEncoder::ESP32RotaryEncoder()
    : m_encoderCount(0)
    , m_lastState(0)
    , m_btnLastState(HIGH)
    , m_btnPressTime(0)
    , m_btnReleaseTime(0)
    , m_btnHoldTriggered(false)
    , m_clickCount(0)
    , m_pendingEventType(EncoderEventType::NONE)
    , m_pendingDelta(0) {
}

void ESP32RotaryEncoder::begin() {
    // 1. Cấu hình chân Pha A & B kèm điện trở kéo lên nội bộ
    pinMode(ENCODER_PIN_CLK, INPUT_PULLUP);
    pinMode(ENCODER_PIN_DT, INPUT_PULLUP);
    pinMode(ENCODER_PIN_SW, INPUT_PULLUP);

    m_lastState = (digitalRead(ENCODER_PIN_CLK) << 1) | digitalRead(ENCODER_PIN_DT);

    // 2. Gắn ngắt trên cả 2 chân Pha A và Pha B để đạt độ phân giải 4X
    attachInterrupt(digitalPinToInterrupt(ENCODER_PIN_CLK), encoder_isr_handler, CHANGE);
    attachInterrupt(digitalPinToInterrupt(ENCODER_PIN_DT), encoder_isr_handler, CHANGE);
}

void IRAM_ATTR ESP32RotaryEncoder::handleInterrupt() {
    uint8_t currState = (digitalRead(ENCODER_PIN_CLK) << 1) | digitalRead(ENCODER_PIN_DT);
    uint8_t index = (m_lastState << 2) | currState;
    m_encoderCount += KNOB_ROTARY_TABLE[index & 0x0F];
    m_lastState = currState;
}

void ESP32RotaryEncoder::loop() {
    uint32_t now = millis();

    // 1. Kiểm tra sự kiện xoay núm (Xử lý 4 nấc = 1 click xúc giác)
    if (m_encoderCount >= 4) {
        m_pendingEventType = EncoderEventType::ROTATE_CW;
        m_pendingDelta = m_encoderCount / 4;
        m_encoderCount = 0;
    } else if (m_encoderCount <= -4) {
        m_pendingEventType = EncoderEventType::ROTATE_CCW;
        m_pendingDelta = m_encoderCount / 4;
        m_encoderCount = 0;
    }

    // 2. Kiểm tra sự kiện nút nhấn tích hợp (Active LOW)
    bool btnState = digitalRead(ENCODER_PIN_SW);

    if (btnState == LOW && m_btnLastState == HIGH) {
        // Nhấn xuống
        m_btnPressTime = now;
        m_btnHoldTriggered = false;
        delay(5); // Chống dội phím (Debounce 5ms)
    } else if (btnState == LOW && m_btnLastState == LOW) {
        // Đang giữ nút
        if (!m_btnHoldTriggered && (now - m_btnPressTime > 600)) {
            m_btnHoldTriggered = true;
            m_pendingEventType = EncoderEventType::BUTTON_HOLD;
        }
    } else if (btnState == HIGH && m_btnLastState == LOW) {
        // Vừa nhả nút
        m_btnReleaseTime = now;
        uint32_t pressDuration = m_btnReleaseTime - m_btnPressTime;
        if (!m_btnHoldTriggered && pressDuration > 30) {
            m_clickCount++;
        }
        delay(5);
    }

    // Xử lý Click đơn hoặc Double click
    if (m_clickCount > 0 && (now - m_btnReleaseTime > 250)) {
        if (m_clickCount == 1) {
            m_pendingEventType = EncoderEventType::BUTTON_CLICK;
        } else if (m_clickCount >= 2) {
            m_pendingEventType = EncoderEventType::BUTTON_DOUBLE;
        }
        m_clickCount = 0;
    }

    m_btnLastState = btnState;
}

bool ESP32RotaryEncoder::getEvent(EncoderEvent* outEvent) {
    if (!outEvent) return false;

    if (m_pendingEventType != EncoderEventType::NONE) {
        outEvent->type = m_pendingEventType;
        outEvent->delta = m_pendingDelta;

        m_pendingEventType = EncoderEventType::NONE;
        m_pendingDelta = 0;
        return true;
    }
    return false;
}
