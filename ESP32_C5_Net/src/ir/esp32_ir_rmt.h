// Phát/học lệnh hồng ngoại bằng khối RMT phần cứng của ESP32-C5 (sóng mang 38 kHz do phần cứng tạo).
#pragma once

#include <Arduino.h>

#define ESP32_IR_TX_PIN   9   // LED IR qua transistor (sóng mang 38 kHz)
#define ESP32_IR_RX_PIN   8   // Mắt thu VS1838B (ngõ ra mức thấp khi có tia IR)

class ESP32SmartIRHub {
public:
    // shortcut: RX dùng 2 khối bộ nhớ RMT = 96 symbol, đủ cho NEC/Sony/Samsung (~34 symbol)
    // nhưng KHÔNG đủ cho frame điều hòa dài (>150 symbol). Cần học remote điều hòa thì chuyển sang RX có DMA.
    static constexpr size_t MAX_SYMBOLS = 96;

    void begin();

    // Học lệnh không chặn: gọi startLearning() rồi hỏi learningDone() trong loop()
    bool startLearning();
    bool learningDone(rmt_data_t* out, size_t* count);   // out phải chứa được MAX_SYMBOLS

    bool send(const rmt_data_t* data, size_t count);

private:
    rmt_data_t m_rx[MAX_SYMBOLS];
    size_t m_rxCount = 0;
    bool m_learning = false;
    bool m_ok = false;
};

extern ESP32SmartIRHub ESPIRHub;
