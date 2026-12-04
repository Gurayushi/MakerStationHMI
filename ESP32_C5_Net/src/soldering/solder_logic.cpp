#include "solder_logic.h"

static bool isActive(MsSolderState s) { return s == MS_SOLDER_HEATING || s == MS_SOLDER_STANDBY; }
static bool isError(MsSolderState s)  { return s == MS_SOLDER_ERROR_SENSOR || s == MS_SOLDER_THERMAL_RUNAWAY; }

void SolderLogic::setTarget(uint16_t c, uint32_t now_ms) {
    if (c < MIN_C) c = MIN_C;
    if (c > MAX_C) c = MAX_C;
    m_userTarget = c;
    m_boostUntil = 0;
    m_lastMotion = now_ms;
    if (!isError(m_state)) m_state = MS_SOLDER_HEATING;   // Chọn nhiệt độ = muốn hàn ngay
}

void SolderLogic::setHeater(bool on, uint32_t now_ms) {
    m_boostUntil = 0;
    m_lastMotion = now_ms;
    m_state = on ? MS_SOLDER_HEATING : MS_SOLDER_OFF;
    resetControl();
}

void SolderLogic::boost(uint32_t now_ms) {
    if (m_state == MS_SOLDER_HEATING) m_boostUntil = (now_ms + BOOST_MS) | 1u;  // |1: 0 nghĩa là "không boost"
}

uint16_t SolderLogic::effectiveTarget(uint32_t now_ms) const {
    if (m_state == MS_SOLDER_STANDBY) return STANDBY_C;
    if (boostActive(now_ms)) {
        uint16_t t = m_userTarget + BOOST_C;
        return t > MAX_C ? MAX_C : t;
    }
    return m_userTarget;
}

uint8_t SolderLogic::step(const SolderInput& in) {
    const uint32_t now = in.now_ms;

    // 1. Luật an toàn chạy trước mọi thứ, kể cả khi đang tắt
    if (!isError(m_state)) {
        if (!in.sensor_ok && m_state != MS_SOLDER_OFF) m_state = MS_SOLDER_ERROR_SENSOR;
        else if (in.sensor_ok && in.temp_c > RUNAWAY_C) m_state = MS_SOLDER_THERMAL_RUNAWAY;
    }

    // 2. Cảm biến rung: cầm tay hàn lên thì thức dậy
    if (in.motion) {
        m_lastMotion = now;
        if (m_state == MS_SOLDER_STANDBY || m_state == MS_SOLDER_SLEEP) m_state = MS_SOLDER_HEATING;
    }
    uint32_t idle = now - m_lastMotion;
    if (m_state == MS_SOLDER_HEATING && idle > STANDBY_AFTER_MS) { m_state = MS_SOLDER_STANDBY; m_boostUntil = 0; }
    if (m_state == MS_SOLDER_STANDBY && idle > SLEEP_AFTER_MS) m_state = MS_SOLDER_SLEEP;
    if (m_boostUntil && !boostActive(now)) m_boostUntil = 0;

    if (!isActive(m_state)) { resetControl(); return 0; }

    // 3. PID: đạo hàm theo nhiệt độ đo (không giật khi đổi target), tích phân chống bão hòa
    float target = effectiveTarget(now);
    float err = target - in.temp_c;
    float deriv = m_haveLast ? -(in.temp_c - m_lastTemp) / PERIOD_S : 0.0f;
    m_lastTemp = in.temp_c;
    m_haveLast = true;
    if (m_duty > 0 && m_duty < 100) {
        m_integral += err * PERIOD_S;
        const float limit = 30.0f / m_ki;   // Khâu I đóng góp tối đa 30 %
        if (m_integral > limit) m_integral = limit;
        if (m_integral < -limit) m_integral = -limit;
    }
    float out = m_kp * err + m_ki * m_integral + m_kd * deriv;
    if (out > 100.0f) out = 100.0f;
    if (out < 0.0f) out = 0.0f;
    m_duty = (uint8_t)out;

    // 4. Phát hiện cảm biến không phản ánh nhiệt mũi (rời khỏi mũi, đứt heater, sai dây).
    //    Chỉ xét khi còn xa target: hàn mạch lớn sát target có thể cấp 100% lâu mà nhiệt đứng yên.
    if (m_duty >= 95 && err >= NO_RISE_ARM_C) {
        if (m_fullSince == 0) { m_fullSince = now | 1u; m_fullStartTemp = in.temp_c; }
        else if (now - m_fullSince >= NO_RISE_MS && in.temp_c - m_fullStartTemp < NO_RISE_MIN_C) {
            m_state = MS_SOLDER_ERROR_SENSOR;
            resetControl();
            return 0;
        }
    } else {
        m_fullSince = 0;
    }
    return m_duty;
}
