#pragma once

#include <Arduino.h>
#include <Wire.h>
#include <stdint.h>

#define SENSOR_I2C_SDA_PIN    0
#define SENSOR_I2C_SCL_PIN    1

#define ADS1115_I2C_ADDR      0x48
#define INA226_I2C_ADDR       0x40
#define SHT31_I2C_ADDR        0x44

// Cầu phân áp ngõ vào DC trước ADS1115 (xem dmm_hardware_guide.md): 190k / 10k = 1:20.
// ADS1115 cấp 3.3 V chỉ chịu tối đa 3.6 V ở chân vào, nên 60 V / 20 = 3.0 V là an toàn.
#define DMM_DC_DIVIDER        20.0f
// Điện trở shunt nối với INA226 (thay R100 có sẵn trên module bằng 5 mΩ): tối đa 81.9 mV / 5 mΩ = 16.4 A
#define DMM_SHUNT_OHM         0.005f

struct DMMReadings {
    bool  voltage_ok;    // ADS1115 có mặt và đọc thành công
    float voltage_dc;
    bool  current_ok;    // INA226 có mặt và đọc thành công
    float current_dc;
    float power_watts;
};

struct EnvironmentReadings {
    bool  ok;            // SHT31 có mặt và CRC đúng
    float temperature_c;
    float humidity_rh;
};

class ESP32SensorHub {
public:
    void begin();
    void loop();
    DMMReadings getDMMReadings() const { return m_dmm; }
    EnvironmentReadings getEnvironmentReadings() const { return m_env; }

private:
    void readADS1115();
    void readINA226();
    void readSHT31();
    static bool probe(uint8_t addr);
    static uint8_t crc8(const uint8_t* data, uint8_t len);

    DMMReadings m_dmm = {};
    EnvironmentReadings m_env = {};
    uint32_t m_lastDMM = 0;
    uint32_t m_lastSHT = 0;
};

extern ESP32SensorHub SensorHub;
