#include "goot_station.h"
#include <esp_timer.h>
#include <esp_task_wdt.h>

GootStation Solder;

// Một chu kỳ 250 ms: đọc nhiệt (heater đã tắt >= 110 ms) -> PID -> bật heater tối đa 140 ms -> tắt.
// MAX31855 cần tới 100 ms cho một lần chuyển đổi, nên phải tắt heater đủ lâu để số đo không dính nhiễu 24 V.
// shortcut: công suất trung bình tối đa ~56 % (≈45 W với mũi 80 W). Nếu đo được can nhiệt cách ly và đọc
// trong lúc đốt vẫn sạch, có thể tăng MAX_ON_MS.
static constexpr uint32_t PERIOD_MS = 250;
static constexpr uint32_t MAX_ON_MS = 140;

void GootStation::begin() {
    pinMode(SOLDER_PIN_HEATER, OUTPUT);
    digitalWrite(SOLDER_PIN_HEATER, LOW);
    pinMode(SOLDER_PIN_TC_CS, OUTPUT);
    digitalWrite(SOLDER_PIN_TC_CS, HIGH);
    pinMode(SOLDER_PIN_TC_SCK, OUTPUT);
    digitalWrite(SOLDER_PIN_TC_SCK, LOW);
    pinMode(SOLDER_PIN_TC_SO, INPUT);
    pinMode(SOLDER_PIN_VIB, INPUT_PULLUP);

    // Timer độc lập tắt heater: task có treo giữa lúc đang đốt thì heater vẫn tắt đúng giờ
    esp_timer_create_args_t args = {};
    args.callback = &GootStation::heaterOffCb;
    args.name = "heater_off";
    esp_timer_create(&args, &m_offTimer);

    xTaskCreate(&GootStation::taskEntry, "solder", 4096, this, 5, nullptr);
}

void GootStation::heaterOffCb(void*) {
    digitalWrite(SOLDER_PIN_HEATER, LOW);
}

void GootStation::taskEntry(void* arg) {
    auto* self = static_cast<GootStation*>(arg);
    esp_task_wdt_add(nullptr);  // Task treo -> watchdog reset chip -> chân heater thả nổi -> trở kéo xuống tắt MOSFET
    TickType_t wake = xTaskGetTickCount();
    for (;;) {
        self->runCycle();
        esp_task_wdt_reset();
        vTaskDelayUntil(&wake, pdMS_TO_TICKS(PERIOD_MS));
    }
}

// MAX31855: đọc 32 bit, SCK nghỉ mức thấp, đọc bit khi SCK thấp
bool GootStation::readThermocouple(float* out_c) {
    uint32_t v = 0;
    digitalWrite(SOLDER_PIN_TC_CS, LOW);
    delayMicroseconds(2);
    for (int i = 0; i < 32; ++i) {
        digitalWrite(SOLDER_PIN_TC_SCK, LOW);
        delayMicroseconds(1);
        v = (v << 1) | (digitalRead(SOLDER_PIN_TC_SO) ? 1u : 0u);
        digitalWrite(SOLDER_PIN_TC_SCK, HIGH);
        delayMicroseconds(1);
    }
    digitalWrite(SOLDER_PIN_TC_SCK, LOW);
    digitalWrite(SOLDER_PIN_TC_CS, HIGH);

    // v == 0: không có module (SO kéo về 0). Bit 16: lỗi chung; bit 0-2: hở mạch / chập GND / chập VCC.
    // Chập GND (SCG) cũng là dấu hiệu can nhiệt dính chung mass với heater -> không được đốt.
    if (v == 0 || (v & 0x00010007u)) return false;
    int32_t raw = (int32_t)v >> 18;  // 14 bit có dấu, 0.25 °C/LSB
    *out_c = raw * 0.25f * SOLDER_TC_GAIN + SOLDER_TC_OFFSET_C;
    return true;
}

void GootStation::runCycle() {
    uint32_t now = millis();

    int t = m_reqTarget.exchange(-1);
    if (t >= 0) m_logic.setTarget((uint16_t)t, now);
    int h = m_reqHeater.exchange(-1);
    if (h >= 0) m_logic.setHeater(h == 1, now);
    if (m_reqBoost.exchange(false)) m_logic.boost(now);

    // Cảm biến bi lăn có thể nằm yên ở trạng thái đóng hoặc mở: chỉ có ĐỔI trạng thái mới là rung
    int vib = digitalRead(SOLDER_PIN_VIB);
    bool motion = (m_lastVib >= 0 && vib != m_lastVib);
    m_lastVib = vib;

    SolderInput in = {now, false, 0.0f, motion};
    in.sensor_ok = readThermocouple(&in.temp_c);
    uint8_t duty = m_logic.step(in);

    uint32_t on_ms = (uint32_t)duty * MAX_ON_MS / 100;
    if (on_ms > 0) {
        digitalWrite(SOLDER_PIN_HEATER, HIGH);
        esp_timer_start_once(m_offTimer, (uint64_t)on_ms * 1000);
    }

    portENTER_CRITICAL(&m_lock);
    m_status.state = m_logic.state();
    m_status.temp_c = in.sensor_ok ? (int16_t)in.temp_c : 0;
    m_status.target_c = m_logic.effectiveTarget(now);
    m_status.user_target_c = m_logic.userTarget();
    m_status.power_pct = duty;
    portEXIT_CRITICAL(&m_lock);
}

SolderStatus GootStation::status() {
    portENTER_CRITICAL(&m_lock);
    SolderStatus s = m_status;
    portEXIT_CRITICAL(&m_lock);
    return s;
}
