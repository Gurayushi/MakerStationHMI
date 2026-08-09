#include "goot_pid.h"
#include "hardware/pwm.h"
#include "hardware/adc.h"
#include "hardware/gpio.h"

GootSolderingCore1 GootController;

GootSolderingCore1::GootSolderingCore1()
    : m_targetTemp(350)
    , m_currentTemp(25)
    , m_powerDuty(0)
    , m_state(SolderingState::OFF)
    , m_kp(12.5f)
    , m_ki(1.8f)
    , m_kd(4.2f)
    , m_integral(0.0f)
    , m_lastError(0.0f)
    , m_lastPIDTime(0)
    , m_lastMotionTime(0)
    , m_boostEndTime(0)
    , m_isBoostActive(false) {
}

void GootSolderingCore1::begin() {
    // 1. Khởi tạo chân PWM MOSFET (GPIO 28)
    gpio_set_function(GOOT_PWM_PIN, GPIO_FUNC_PWM);
    uint slice_num = pwm_gpio_to_slice_num(GOOT_PWM_PIN);
    pwm_set_wrap(slice_num, 1000); // 1000 nấc độ mịn (0 - 1000)
    pwm_set_chan_level(slice_num, pwm_gpio_to_channel(GOOT_PWM_PIN), 0); // Mặc định tắt
    pwm_set_enabled(slice_num, true);

    // 2. Khởi tạo ADC1 (GPIO 27) đọc can nhiệt
    adc_init();
    adc_gpio_init(GOOT_ADC_PIN);
    adc_select_input(1); // ADC1 tương ứng GPIO 27

    // 3. Khởi tạo chân cảm biến rung (GPIO 22)
    gpio_init(GOOT_VIB_PIN);
    gpio_set_dir(GOOT_VIB_PIN, GPIO_IN);
    gpio_pull_up(GOOT_VIB_PIN);

    m_lastPIDTime = millis();
    m_lastMotionTime = millis();
    m_state = SolderingState::OFF;
}

void GootSolderingCore1::loop50Hz() {
    uint32_t now = millis();
    
    // Vòng lặp PID thực thi đúng chu kỳ 20ms (50 Hz)
    if (now - m_lastPIDTime < 20) {
        return;
    }
    m_lastPIDTime = now;

    // 1. Kiểm tra cảm biến rung gác tay
    checkSleepSensor();

    // 2. Kiểm tra chế độ Boost tạm thời
    if (m_isBoostActive && now > m_boostEndTime) {
        m_isBoostActive = false;
        m_targetTemp -= 50; // Trả về nhiệt độ cũ
    }

    // 3. Nếu đang ở trạng thái TẮT hoặc LỖI -> Tắt PWM tuyệt đối
    if (m_state == SolderingState::OFF || m_state == SolderingState::SLEEP ||
        m_state == SolderingState::ERROR_SENSOR || m_state == SolderingState::THERMAL_RUNAWAY) {
        uint slice = pwm_gpio_to_slice_num(GOOT_PWM_PIN);
        pwm_set_chan_level(slice, pwm_gpio_to_channel(GOOT_PWM_PIN), 0);
        m_powerDuty = 0;
        
        // Vẫn đọc nhiệt độ nguội
        float t = readThermocoupleTemp();
        m_currentTemp = (uint16_t)t;
        return;
    }

    // 4. CHU KỲ GIA NHIỆT & LẤY MẪU AN TOÀN (20ms Period)
    // Tạm ngắt PWM trong 4ms để đường tín hiệu can nhiệt sạch 100%
    uint slice = pwm_gpio_to_slice_num(GOOT_PWM_PIN);
    pwm_set_chan_level(slice, pwm_gpio_to_channel(GOOT_PWM_PIN), 0);
    delayMicroseconds(1000); // Chờ 1ms để tiêu tán điện tích cảm ứng

    // Đọc nhiệt độ thực tế từ ADC
    float currentT = readThermocoupleTemp();
    m_currentTemp = (uint16_t)currentT;

    // Kiểm tra an toàn cảm biến
    if (currentT > 480.0f) {
        emergencyShutdown(SolderingState::THERMAL_RUNAWAY);
        return;
    }
    if (currentT < 5.0f && m_state == SolderingState::HEATING) {
        emergencyShutdown(SolderingState::ERROR_SENSOR);
        return;
    }

    // 5. Cập nhật thuật toán PID
    updatePID(currentT);

    // 6. Áp dụng mức PWM gia nhiệt cho 16ms còn lại của chu kỳ
    uint16_t pwm_level = (uint16_t)(m_powerDuty * 10); // 0 - 1000
    pwm_set_chan_level(slice, pwm_gpio_to_channel(GOOT_PWM_PIN), pwm_level);
}

float GootSolderingCore1::readThermocoupleTemp() {
    // Đọc trung bình 8 mẫu ADC để triệt tiêu nhiễu lượng tử
    uint32_t raw_sum = 0;
    for (int i = 0; i < 8; ++i) {
        raw_sum += adc_read();
        delayMicroseconds(50);
    }
    float raw_avg = (float)raw_sum / 8.0f;

    // Đổi từ giá trị ADC 12-bit (0 - 4095) sang mili-Volt
    // V_adc = (raw_avg / 4095.0f) * 3.3V
    // Mạch Op-Amp vi sai AD8551 có hệ số khuếch đại Gain = 150x
    // Điện áp can nhiệt Goot: ~33 uV / °C (0.033 mV / °C)
    float v_adc_mv = (raw_avg / 4095.0f) * 3300.0f;
    float v_sensor_mv = v_adc_mv / 150.0f;
    
    // Công thức chuyển đổi sang °C (Cộng bù nhiệt độ môi trường 25°C)
    float tempC = (v_sensor_mv / 0.033f) + 25.0f;
    if (tempC < 0.0f) tempC = 0.0f;
    return tempC;
}

void GootSolderingCore1::updatePID(float currentTemp) {
    float error = (float)m_targetTemp - currentTemp;

    // Khâu Tích phân (Integral với Anti-windup)
    if (m_powerDuty > 0 && m_powerDuty < 100) {
        m_integral += error * 0.02f; // dt = 20ms = 0.02s
        if (m_integral > 50.0f) m_integral = 50.0f;
        if (m_integral < -50.0f) m_integral = -50.0f;
    }

    // Khâu Vi phân (Derivative)
    float derivative = (error - m_lastError) / 0.02f;
    m_lastError = error;

    // Tính toán đầu ra công suất
    float output = (m_kp * error) + (m_ki * m_integral) + (m_kd * derivative);

    if (output > 100.0f) output = 100.0f;
    if (output < 0.0f) output = 0.0f;

    m_powerDuty = (uint8_t)output;
}

void GootSolderingCore1::checkSleepSensor() {
    // Nếu có rung lắc (người dùng đang cầm tay hàn)
    if (gpio_get(GOOT_VIB_PIN) == 0) {
        m_lastMotionTime = millis();
        if (m_state == SolderingState::STANDBY || m_state == SolderingState::SLEEP) {
            m_state = SolderingState::HEATING; // Thức dậy ngay lập tức
        }
    }

    uint32_t idleTime = millis() - m_lastMotionTime;

    // Sau 3 phút không cử động -> Chuyển sang STANDBY (hạ về 200°C chống cháy mũi)
    if (idleTime > 180000 && m_state == SolderingState::HEATING) {
        m_state = SolderingState::STANDBY;
        m_targetTemp = 200;
    }

    // Sau 10 phút không cử động -> Chuyển sang SLEEP (Tắt hoàn toàn gia nhiệt)
    if (idleTime > 600000 && m_state == SolderingState::STANDBY) {
        m_state = SolderingState::SLEEP;
    }
}

void GootSolderingCore1::emergencyShutdown(SolderingState errorState) {
    m_state = errorState;
    uint slice = pwm_gpio_to_slice_num(GOOT_PWM_PIN);
    pwm_set_chan_level(slice, pwm_gpio_to_channel(GOOT_PWM_PIN), 0);
    m_powerDuty = 0;
}

void GootSolderingCore1::setTargetTemperature(uint16_t targetC) {
    if (targetC >= 100 && targetC <= 450) {
        m_targetTemp = targetC;
        if (m_state == SolderingState::OFF || m_state == SolderingState::STANDBY || m_state == SolderingState::SLEEP) {
            m_state = SolderingState::HEATING;
            m_lastMotionTime = millis();
        }
    }
}

void GootSolderingCore1::setHeaterState(bool enable) {
    if (enable) {
        m_state = SolderingState::HEATING;
        m_lastMotionTime = millis();
    } else {
        m_state = SolderingState::OFF;
    }
}

void GootSolderingCore1::triggerBoost(uint16_t boostDegreesC, uint32_t durationMs) {
    if (m_state == SolderingState::HEATING && !m_isBoostActive) {
        m_isBoostActive = true;
        m_targetTemp += boostDegreesC;
        if (m_targetTemp > 450) m_targetTemp = 450;
        m_boostEndTime = millis() + durationMs;
    }
}

SolderingTelemetry GootSolderingCore1::getTelemetry() const {
    return {m_currentTemp, m_targetTemp, m_powerDuty, m_state};
}
