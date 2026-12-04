#include "rotary_encoder.h"

ESP32RotaryEncoder KnobEncoder;

// Bảng chuyển trạng thái Gray code: bỏ qua các bước nhảy không hợp lệ do dội tiếp điểm
static const int8_t kQuad[16] = {0, -1, 1, 0, 1, 0, 0, -1, -1, 0, 0, 1, 0, 1, -1, 0};

static void IRAM_ATTR encoderIsr() { KnobEncoder.handleInterrupt(); }

void ESP32RotaryEncoder::begin() {
    pinMode(ENCODER_PIN_CLK, INPUT_PULLUP);
    pinMode(ENCODER_PIN_DT, INPUT_PULLUP);
    pinMode(ENCODER_PIN_SW, INPUT_PULLUP);
    m_lastAB = (digitalRead(ENCODER_PIN_CLK) << 1) | digitalRead(ENCODER_PIN_DT);
    attachInterrupt(digitalPinToInterrupt(ENCODER_PIN_CLK), encoderIsr, CHANGE);
    attachInterrupt(digitalPinToInterrupt(ENCODER_PIN_DT), encoderIsr, CHANGE);
}

void IRAM_ATTR ESP32RotaryEncoder::handleInterrupt() {
    uint8_t ab = (digitalRead(ENCODER_PIN_CLK) << 1) | digitalRead(ENCODER_PIN_DT);
    m_edges += kQuad[((m_lastAB << 2) | ab) & 0x0F];
    m_lastAB = ab;
}

int16_t ESP32RotaryEncoder::detents() const {
    return (int16_t)(m_edges / 4);  // Đọc 32 bit là nguyên tử trên RISC-V, không cần khóa ngắt
}

MsButtonEvent ESP32RotaryEncoder::takeButtonEvent() {
    MsButtonEvent e = m_event;
    m_event = MS_BTN_NONE;
    return e;
}

void ESP32RotaryEncoder::loop() {
    uint32_t now = millis();
    bool down = digitalRead(ENCODER_PIN_SW) == LOW;

    // Chống dội: chỉ nhận trạng thái mới khi cách lần đổi trước >= 20 ms
    if (down != m_btnDown && now - m_btnChangeAt >= 20) {
        m_btnDown = down;
        m_btnChangeAt = now;
        if (down) {
            m_pressAt = now;
            m_holdFired = false;
        } else {
            m_releaseAt = now;
            if (!m_holdFired) m_clicks++;
        }
    }

    if (m_btnDown && !m_holdFired && now - m_pressAt > 600) {
        m_holdFired = true;
        m_clicks = 0;
        m_event = MS_BTN_HOLD;
    }

    if (!m_btnDown && m_clicks > 0 && now - m_releaseAt > 250) {
        m_event = (m_clicks == 1) ? MS_BTN_CLICK : MS_BTN_DOUBLE;
        m_clicks = 0;
    }
}
