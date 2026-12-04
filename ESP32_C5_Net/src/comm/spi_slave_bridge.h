#pragma once

#include <Arduino.h>
#include <driver/spi_slave.h>
#include "makerstation_protocol.h"

// Chân SPI2 slave đi qua IOMUX (không qua GPIO matrix) để giữ timing tốt
#define C5_PIN_SCK   6   // <- RP2350 GPIO 2
#define C5_PIN_MOSI  7   // <- RP2350 GPIO 3 (GPIO7 strapping JTAG: chỉ có tác dụng khi đã đốt eFuse JTAG_SEL)
#define C5_PIN_MISO  2   // -> RP2350 GPIO 4
#define C5_PIN_CS   10   // <- RP2350 GPIO 5

struct MsCommand {
    uint8_t cmd;
    uint8_t payload[MS_PAYLOAD_LEN];
};

class ESP32C5SPISlave {
public:
    void begin();
    // Gói telemetry sẽ gửi ở lượt hỏi kế tiếp của RP2350
    void setTelemetry(const MsTelemetry& t);
    // Gọi thường xuyên trong loop(). Trả về true khi RP2350 vừa gửi một lệnh hợp lệ (khác POLL).
    bool poll(MsCommand* out);

private:
    void queue();
    MsTelemetry m_telemetry = {};
    spi_slave_transaction_t m_trans = {};
    bool m_queued = false;
};

extern ESP32C5SPISlave SPISlaveBridge;
