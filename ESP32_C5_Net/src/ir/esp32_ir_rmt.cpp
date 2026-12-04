#include "esp32_ir_rmt.h"

ESP32SmartIRHub ESPIRHub;

void ESP32SmartIRHub::begin() {
    // Tick 1 µs. Sóng mang 38 kHz, duty 33 % chỉ áp lên mức HIGH của symbol.
    m_ok = rmtInit(ESP32_IR_TX_PIN, RMT_TX_MODE, RMT_MEM_NUM_BLOCKS_1, 1000000) &&
           rmtSetCarrier(ESP32_IR_TX_PIN, true, true, 38000, 0.33f) &&
           rmtSetEOT(ESP32_IR_TX_PIN, LOW) &&
           rmtInit(ESP32_IR_RX_PIN, RMT_RX_MODE, RMT_MEM_NUM_BLOCKS_2, 1000000) &&
           rmtSetRxMaxThreshold(ESP32_IR_RX_PIN, 12000) &&   // Im lặng 12 ms = hết frame
           rmtSetRxMinThreshold(ESP32_IR_RX_PIN, 100);       // Lọc gai < 100 µs
}

bool ESP32SmartIRHub::startLearning() {
    if (!m_ok || m_learning) return false;
    m_rxCount = MAX_SYMBOLS;
    m_learning = rmtReadAsync(ESP32_IR_RX_PIN, m_rx, &m_rxCount);
    return m_learning;
}

bool ESP32SmartIRHub::learningDone(rmt_data_t* out, size_t* count) {
    if (!m_learning || !rmtReceiveCompleted(ESP32_IR_RX_PIN)) return false;
    m_learning = false;
    size_t n = m_rxCount > MAX_SYMBOLS ? MAX_SYMBOLS : m_rxCount;
    // VS1838B kéo LOW khi có tia IR -> đảo mức để phát lại: mức HIGH = bật sóng mang
    for (size_t i = 0; i < n; ++i) {
        out[i] = m_rx[i];
        out[i].level0 = !m_rx[i].level0;
        out[i].level1 = !m_rx[i].level1;
    }
    *count = n;
    return n > 4;
}

bool ESP32SmartIRHub::send(const rmt_data_t* data, size_t count) {
    if (!m_ok || !data || count == 0) return false;
    return rmtWrite(ESP32_IR_TX_PIN, const_cast<rmt_data_t*>(data), count, 200);
}
