#pragma once

#include <Arduino.h>
#include <Wire.h>
#include <stdint.h>

// Chân Bus I2C trên ESP32-C5 dành riêng cho cảm biến
#define SENSOR_I2C_SDA_PIN    0   // GPIO 0
#define SENSOR_I2C_SCL_PIN    1   // GPIO 1

// Địa chỉ I2C của các chip đo lường
#define ADS1115_I2C_ADDR      0x48 // 16-bit 4-Ch ADC
#define INA226_I2C_ADDR       0x40 // High-side Current & Power Monitor

struct DMMReadings {
    float voltage_dc;    // Điện áp DC đo từ ADS1115 (0 - 60.00V)
    float current_dc;    // Dòng điện DC đo từ INA226 (0 - 20.00A)
    float power_watts;   // Công suất tức thời (W)
    float resistance_ohm;// Điện trở đo được (0 - 10M Ohm)
};

class ESP32SensorHub {
public:
    ESP32SensorHub();
    void begin();
    void loop();

    // Lấy số đo DMM mới nhất
    DMMReadings getDMMReadings() const;

private:
    void readADS1115();
    void readINA226();

    float m_voltageDC;
    float m_currentDC;
    float m_powerWatts;
    float m_resistanceOhm;

    uint32_t m_lastSampleTime;
    bool m_adsAvailable;
    bool m_inaAvailable;
};

extern ESP32SensorHub SensorHub;
