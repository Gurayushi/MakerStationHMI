// Trạm hàn Goot RX-80HRT trên ESP32-C5: MAX31855 (đọc can nhiệt) + MOSFET heater + cảm biến rung.
// Chạy trong task FreeRTOS riêng, ưu tiên cao hơn loop(), nên Wi-Fi/I2C chặn loop không ảnh hưởng PID.
#pragma once

#include <Arduino.h>
#include <atomic>
#include <esp_timer.h>
#include "solder_logic.h"

#define SOLDER_PIN_TC_SCK   24  // MAX31855 SCK
#define SOLDER_PIN_TC_SO    25  // MAX31855 SO (strapping SDIO, không ảnh hưởng boot)
#define SOLDER_PIN_TC_CS    26  // MAX31855 CS (strapping boot, chỉ có tác dụng khi GPIO28 = 0)
#define SOLDER_PIN_HEATER   23  // Ngõ vào module MOSFET. BẮT BUỘC trở 10k kéo xuống GND trên mạch
#define SOLDER_PIN_VIB       3  // Cảm biến rung SW-18020P về GND, dùng pull-up nội

// Hiệu chỉnh can nhiệt: MAX31855K tính theo can nhiệt loại K. Nếu mũi Goot không phải loại K,
// đo bằng nhiệt kế mũi hàn ở 2 điểm (vd 250 °C và 400 °C) rồi chỉnh 2 số này.
#define SOLDER_TC_GAIN      1.0f
#define SOLDER_TC_OFFSET_C  0.0f

struct SolderStatus {
    MsSolderState state;
    int16_t  temp_c;
    uint16_t target_c;
    uint16_t user_target_c;
    uint8_t  power_pct;
};

class GootStation {
public:
    void begin();

    // Gọi từ loop()/SPI: chỉ ghi yêu cầu, task trạm hàn áp dụng ở chu kỳ kế tiếp (<= 250 ms)
    void requestTarget(uint16_t c) { m_reqTarget.store(c); }
    void requestHeater(bool on)    { m_reqHeater.store(on ? 1 : 0); }
    void requestBoost()            { m_reqBoost.store(true); }

    SolderStatus status();

private:
    static void taskEntry(void* arg);
    static void heaterOffCb(void* arg);
    void runCycle();
    bool readThermocouple(float* out_c);

    SolderLogic m_logic;
    esp_timer_handle_t m_offTimer = nullptr;
    std::atomic<int>  m_reqTarget{-1};
    std::atomic<int>  m_reqHeater{-1};
    std::atomic<bool> m_reqBoost{false};
    std::atomic<bool> m_motion{false};
    int m_lastVib = -1;

    portMUX_TYPE m_lock = portMUX_INITIALIZER_UNLOCKED;
    SolderStatus m_status = {MS_SOLDER_OFF, 0, 0, 350, 0};
};

extern GootStation Solder;
