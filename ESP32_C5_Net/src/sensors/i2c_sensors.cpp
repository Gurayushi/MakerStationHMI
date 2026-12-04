#include "i2c_sensors.h"

ESP32SensorHub SensorHub;

bool ESP32SensorHub::probe(uint8_t addr) {
    Wire.beginTransmission(addr);
    return Wire.endTransmission() == 0;
}

void ESP32SensorHub::begin() {
    Wire.begin(SENSOR_I2C_SDA_PIN, SENSOR_I2C_SCL_PIN, 400000);

    // ADS1115: OS=1, MUX=AIN0-GND, PGA=±4.096 V, chế độ liên tục, 860 SPS, tắt comparator
    if (probe(ADS1115_I2C_ADDR)) {
        Wire.beginTransmission(ADS1115_I2C_ADDR);
        Wire.write(0x01);
        Wire.write(0xC2);
        Wire.write(0xE3);
        Wire.endTransmission();
    }
}

void ESP32SensorHub::loop() {
    uint32_t now = millis();
    if (now - m_lastDMM >= 20) {
        m_lastDMM = now;
        readADS1115();
        readINA226();
    }
    if (now - m_lastSHT >= 1000) {
        m_lastSHT = now;
        readSHT31();
    }
}

// Đọc thanh ghi 16 bit. Trả về false khi chip không trả lời (rút dây, hỏng) -> số đo bị đánh dấu không hợp lệ.
static bool readReg16(uint8_t addr, uint8_t reg, int16_t* out) {
    Wire.beginTransmission(addr);
    Wire.write(reg);
    if (Wire.endTransmission() != 0) return false;
    if (Wire.requestFrom(addr, (uint8_t)2) != 2) return false;
    *out = (int16_t)((Wire.read() << 8) | Wire.read());
    return true;
}

void ESP32SensorHub::readADS1115() {
    int16_t raw;
    m_dmm.voltage_ok = readReg16(ADS1115_I2C_ADDR, 0x00, &raw);
    if (!m_dmm.voltage_ok) return;
    float v = raw * 0.000125f * DMM_DC_DIVIDER;  // 125 µV/LSB ở PGA ±4.096 V
    m_dmm.voltage_dc = v < 0 ? 0 : v;
}

void ESP32SensorHub::readINA226() {
    int16_t raw;
    m_dmm.current_ok = readReg16(INA226_I2C_ADDR, 0x01, &raw);  // Shunt voltage, 2.5 µV/LSB
    if (!m_dmm.current_ok) return;
    float a = (raw * 2.5e-6f) / DMM_SHUNT_OHM;
    m_dmm.current_dc = a < 0 ? 0 : a;
    m_dmm.power_watts = m_dmm.voltage_ok ? m_dmm.voltage_dc * m_dmm.current_dc : 0;
}

uint8_t ESP32SensorHub::crc8(const uint8_t* data, uint8_t len) {
    uint8_t crc = 0xFF;
    for (uint8_t i = 0; i < len; i++) {
        crc ^= data[i];
        for (uint8_t b = 0; b < 8; ++b) crc = (crc & 0x80) ? (uint8_t)((crc << 1) ^ 0x31) : (uint8_t)(crc << 1);
    }
    return crc;
}

void ESP32SensorHub::readSHT31() {
    m_env.ok = false;
    Wire.beginTransmission(SHT31_I2C_ADDR);
    Wire.write(0x24);  // Single shot, high repeatability, không clock stretching
    Wire.write(0x00);
    if (Wire.endTransmission() != 0) return;
    delay(16);
    uint8_t b[6];
    if (Wire.requestFrom((uint8_t)SHT31_I2C_ADDR, (uint8_t)6) != 6) return;
    for (int i = 0; i < 6; ++i) b[i] = Wire.read();
    if (crc8(&b[0], 2) != b[2] || crc8(&b[3], 2) != b[5]) return;
    m_env.temperature_c = -45.0f + 175.0f * (uint16_t)((b[0] << 8) | b[1]) / 65535.0f;
    m_env.humidity_rh = 100.0f * (uint16_t)((b[3] << 8) | b[4]) / 65535.0f;
    m_env.ok = true;
}
