// Logic điều khiển trạm hàn Goot: máy trạng thái + PID + các luật an toàn.
// Không phụ thuộc phần cứng để test được trên PC (tests/test_host.cpp).
#pragma once

#include <stdint.h>
#include "makerstation_protocol.h"

struct SolderInput {
    uint32_t now_ms;
    bool     sensor_ok;   // false: MAX31855 báo lỗi / không đọc được
    float    temp_c;
    bool     motion;      // Cảm biến rung đổi trạng thái kể từ chu kỳ trước
};

class SolderLogic {
public:
    static constexpr float    PERIOD_S          = 0.25f;   // Mỗi step() là một chu kỳ 250 ms
    static constexpr uint16_t MIN_C             = 100;
    static constexpr uint16_t MAX_C             = 450;
    static constexpr uint16_t STANDBY_C         = 200;
    static constexpr uint16_t BOOST_C           = 50;
    static constexpr uint32_t BOOST_MS          = 30000;
    static constexpr uint32_t STANDBY_AFTER_MS  = 3UL * 60 * 1000;
    static constexpr uint32_t SLEEP_AFTER_MS    = 10UL * 60 * 1000;
    static constexpr float    RUNAWAY_C         = 480.0f;
    // Cấp ~100% liên tục NO_RISE_MS mà nhiệt tăng chưa tới NO_RISE_MIN_C -> cảm biến không nằm trong mũi / đứt heater
    static constexpr uint32_t NO_RISE_MS        = 15000;
    static constexpr float    NO_RISE_MIN_C     = 15.0f;
    static constexpr float    NO_RISE_ARM_C     = 50.0f;   // Chỉ kiểm khi nhiệt còn thấp hơn target từ 50 °C trở lên

    // Lệnh từ người dùng
    void setTarget(uint16_t c, uint32_t now_ms);
    void setHeater(bool on, uint32_t now_ms);   // Bật lại cũng là cách xóa lỗi đã chốt
    void boost(uint32_t now_ms);

    // Chạy một chu kỳ điều khiển, trả về công suất 0-100 %
    uint8_t step(const SolderInput& in);

    MsSolderState state() const { return m_state; }
    uint16_t effectiveTarget(uint32_t now_ms) const;
    uint16_t userTarget() const { return m_userTarget; }
    uint8_t  duty() const { return m_duty; }

private:
    bool boostActive(uint32_t now_ms) const { return m_boostUntil != 0 && (int32_t)(m_boostUntil - now_ms) > 0; }
    void resetControl() { m_integral = 0; m_haveLast = false; m_duty = 0; m_fullSince = 0; }

    MsSolderState m_state = MS_SOLDER_OFF;
    uint16_t m_userTarget = 350;      // Người dùng đặt; standby/boost KHÔNG ghi đè giá trị này
    uint32_t m_boostUntil = 0;
    uint32_t m_lastMotion = 0;

    // PID (cần tune lại trên phần cứng thật)
    float m_kp = 12.5f, m_ki = 1.8f, m_kd = 4.2f;
    float m_integral = 0;
    float m_lastTemp = 0;
    bool  m_haveLast = false;
    uint8_t m_duty = 0;

    uint32_t m_fullSince = 0;         // Thời điểm bắt đầu chuỗi công suất ~100%
    float    m_fullStartTemp = 0;
};
