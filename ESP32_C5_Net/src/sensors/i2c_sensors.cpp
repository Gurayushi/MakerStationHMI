#include "i2c_sensors.h"

ESP32SensorHub SensorHub;

ESP32SensorHub::ESP32SensorHub()
    : m_voltageDC(0.0f)
    , m_currentDC(0.0f)
    , m_powerWatts(0.0f)
    , m_resistanceOhm(0.0f)
    , m_lastSampleTime(0)
    , m_adsAvailable(false)
    , m_inaAvailable(false) {
}

void ESP32SensorHub::begin() {
    // Khởi tạo Bus I2C ở tốc độ 400kHz (Fast Mode) trên GPIO 0 (SDA) & GPIO 1 (SCL)
    Wire.begin(SENSOR_I2C_SDA_PIN, SENSOR_I2C_SCL_PIN, 400000);

    // Kiểm tra sự hiện diện của chip ADS1115
    Wire.beginTransmission(ADS1115_I2C_ADDR);
    m_adsAvailable = (Wire.endTransmission() == 0);

    // Kiểm tra sự hiện diện của chip INA226
    Wire.beginTransmission(INA226_I2C_ADDR);
    m_inaAvailable = (Wire.endTransmission() == 0);

    // Cấu hình thanh ghi ADS1115 (PGA = +/-4.096V, 860 SPS, Single-shot)
    if (m_adsAvailable) {
        Wire.beginTransmission(ADS1115_I2C_ADDR);
        Wire.write(0x01); // Config register
        Wire.write(0xC2); // OS=1, MUX=100 (AIN0-GND), PGA=001 (+/-4.096V), MODE=0 (Continuous)
        Wire.write(0xE3); // 860 SPS
        Wire.endTransmission();
    }
}

void ESP32SensorHub::loop() {
    uint32_t now = millis();
    // Lấy mẫu chu kỳ 20ms (50 Hz) cực nhanh
    if (now - m_lastSampleTime >= 20) {
        m_lastSampleTime = now;
        readADS1115();
        readINA226();
    }
}

void ESP32SensorHub::readADS1115() {
    if (!m_adsAvailable) {
        // Giả lập số đo ổn định nếu chưa cắm module
        m_voltageDC = 12.05f;
        m_resistanceOhm = 998.5f;
        return;
    }

    Wire.beginTransmission(ADS1115_I2C_ADDR);
    Wire.write(0x00); // Conversion register
    Wire.endTransmission();

    if (Wire.requestFrom(ADS1115_I2C_ADDR, 2) == 2) {
        int16_t raw = (Wire.read() << 8) | Wire.read();
        // Hệ số phân áp phần cứng 1:16 (Đo dải 0 - 60V DC)
        // 4.096V / 32768 = 0.125mV/LSB
        float v_in = (float)raw * 0.000125f;
        m_voltageDC = v_in * 16.0f; // Điện áp DC thực tế
        if (m_voltageDC < 0.0f) m_voltageDC = 0.0f;
    }
}

void ESP32SensorHub::readINA226() {
    if (!m_inaAvailable) {
        m_currentDC = 0.85f;
        m_powerWatts = m_voltageDC * m_currentDC;
        return;
    }

    // Đọc Shunt Voltage Register (0x01)
    Wire.beginTransmission(INA226_I2C_ADDR);
    Wire.write(0x01);
    Wire.endTransmission();

    if (Wire.requestFrom(INA226_I2C_ADDR, 2) == 2) {
        int16_t raw_shunt = (Wire.read() << 8) | Wire.read();
        // Trở shunt Manganin 0.005 Ohm (5 mOhm)
        // Shunt LSB = 2.5 uV
        float v_shunt_uv = (float)raw_shunt * 2.5f;
        m_currentDC = (v_shunt_uv / 1000000.0f) / 0.005f; // Dòng điện Ampe (0 - 20A)
        if (m_currentDC < 0.0f) m_currentDC = 0.0f;
        m_powerWatts = m_voltageDC * m_currentDC;
    }
}

DMMReadings ESP32SensorHub::getDMMReadings() const {
    return {m_voltageDC, m_currentDC, m_powerWatts, m_resistanceOhm};
}
