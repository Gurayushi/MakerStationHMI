#pragma once

#include <Arduino.h>
#include <stdint.h>
#include <stdbool.h>

// Chân phần cứng Trạm hàn Goot RX-80HRT
#define GOOT_ADC_PIN       27   // ADC1: Đọc can nhiệt qua Op-Amp vi sai AD8551
#define GOOT_PWM_PIN       28   // GPIO 28: Xung PWM điều khiển N-MOSFET AOD4184
#define GOOT_VIB_PIN       22   // GPIO 22: Cảm biến rung SW-18020P (Gác tay hàn)

// Trạng thái vận hành của Trạm hàn
enum class SolderingState {
    OFF,            // Tắt gia nhiệt hoàn toàn
    HEATING,        // Đang đốt nhiệt (PID Running)
    STANDBY,        // Chế độ chờ (Hạ về 200°C khi không dùng)
    SLEEP,          // Chế độ ngủ sâu (Tắt nhiệt sau 10 phút gác tay)
    ERROR_SENSOR,   // Lỗi: Đứt hoặc hở cảm biến can nhiệt
    THERMAL_RUNAWAY // Lỗi: Quá nhiệt khẩn cấp
};

// Cấu trúc gói tin đồng bộ giữa Core 0 và Core 1 qua SIO FIFO
struct SolderingTelemetry {
    uint16_t currentTempC;  // Nhiệt độ thực tế đầu mũi hàn (°C)
    uint16_t targetTempC;   // Nhiệt độ mục tiêu cài đặt (°C)
    uint8_t  powerDuty;     // Công suất gia nhiệt thực tế (0 - 100%)
    SolderingState state;   // Trạng thái trạm hàn
};

class GootSolderingCore1 {
public:
    GootSolderingCore1();
    
    // Khởi tạo phần cứng (Chạy trên Core 1)
    void begin();
    
    // Vòng lặp PID thời gian thực 50Hz (Chạy độc quyền trên Core 1)
    void loop50Hz();
    
    // Điều khiển từ Core 0 gửi sang
    void setTargetTemperature(uint16_t targetC);
    void setHeaterState(bool enable);
    void triggerBoost(uint16_t boostDegreesC = 50, uint32_t durationMs = 30000);
    
    // Lấy thông số telemetry gửi về Core 0
    SolderingTelemetry getTelemetry() const;

private:
    float readThermocoupleTemp(); // Đọc ADC trong chu kỳ ngắt an toàn 5ms
    void updatePID(float currentTemp);
    void checkSleepSensor();
    void emergencyShutdown(SolderingState errorState);

    uint16_t m_targetTemp;
    uint16_t m_currentTemp;
    uint8_t  m_powerDuty;
    SolderingState m_state;

    // Các thông số PID chuẩn công nghiệp
    float m_kp;
    float m_ki;
    float m_kd;
    float m_integral;
    float m_lastError;

    uint32_t m_lastPIDTime;
    uint32_t m_lastMotionTime;
    uint32_t m_boostEndTime;
    bool     m_isBoostActive;
};

// Đối tượng trạm hàn toàn cục trên Core 1
extern GootSolderingCore1 GootController;
