#include "spi_slave_bridge.h"
#include <string.h>

ESP32C5SPISlave SPISlaveBridge;

ESP32C5SPISlave::ESP32C5SPISlave() : m_hasNewData(false), m_initialized(false) {
    memset(&m_cachedTelemetry, 0, sizeof(m_cachedTelemetry));
}

void ESP32C5SPISlave::begin() {
    if (m_initialized) return;

    // 1. Cấu hình chân báo ngắt IRQ Handshake (Active LOW)
    pinMode(C5_PIN_IRQ_NOTIFY, OUTPUT);
    digitalWrite(C5_PIN_IRQ_NOTIFY, HIGH); // Mặc định ở mức HIGH (Không có dữ liệu)

    // 2. Cấu hình bus SPI Slave
    spi_bus_config_t buscfg = {};
    buscfg.mosi_io_num = C5_PIN_MOSI;
    buscfg.miso_io_num = C5_PIN_MISO;
    buscfg.sclk_io_num = C5_PIN_SCK;
    buscfg.quadwp_io_num = -1;
    buscfg.quadhd_io_num = -1;

    spi_slave_interface_config_t slvcfg = {};
    slvcfg.mode = 0; // Mode 0 (CPOL=0, CPHA=0)
    slvcfg.spics_io_num = C5_PIN_CS;
    slvcfg.queue_size = 3;
    slvcfg.flags = 0;

    // Khởi tạo SPI Slave với DMA kênh 2
    spi_slave_initialize(SPI2_HOST, &buscfg, &slvcfg, SPI_DMA_CH_AUTO);

    m_initialized = true;
}

void ESP32C5SPISlave::updateTelemetry(const SystemTelemetryPacket& packet) {
    memcpy(&m_cachedTelemetry, &packet, sizeof(SystemTelemetryPacket));
    m_hasNewData = true;
    notifyRP2350(); // Báo ngắt sang RP2350 để kéo dữ liệu về ngay
}

void ESP32C5SPISlave::notifyRP2350() {
    digitalWrite(C5_PIN_IRQ_NOTIFY, LOW);
    delayMicroseconds(5);
    digitalWrite(C5_PIN_IRQ_NOTIFY, HIGH);
}

void ESP32C5SPISlave::loop() {
    if (!m_initialized) return;

    uint8_t tx_buf[sizeof(SystemTelemetryPacket) + 6];
    uint8_t rx_buf[sizeof(SystemTelemetryPacket) + 6];
    memset(tx_buf, 0, sizeof(tx_buf));
    memset(rx_buf, 0, sizeof(rx_buf));

    // Nạp sẵn khung dữ liệu Telemetry vào bộ đệm phát DMA
    tx_buf[0] = 0x5A;
    tx_frame_ready:
    tx_buf[1] = 0xA5;
    tx_buf[2] = 0x02; // CMD_POLL_TELEMETRY
    tx_buf[3] = sizeof(SystemTelemetryPacket);
    memcpy(&tx_buf[4], &m_cachedTelemetry, sizeof(SystemTelemetryPacket));

    spi_slave_transaction_t t = {};
    t.length = sizeof(tx_buf) * 8; // Đơn vị tính bằng bit
    t.tx_buffer = tx_buf;
    t.rx_buffer = rx_buf;

    // Chờ phiên truyền nhận SPI từ RP2350 Master (Non-blocking timeout 50ms)
    esp_err_t ret = spi_slave_transmit(SPI2_HOST, &t, pdMS_TO_TICKS(50));
    if (ret == ESP_OK) {
        // Kiểm tra xem RP2350 có gửi lệnh điều khiển sang không
        if (rx_buf[0] == 0x5A && rx_buf[1] == 0xA5) {
            processReceivedCommand(rx_buf, sizeof(rx_buf));
        }
    }
}

void ESP32C5SPISlave::processReceivedCommand(const uint8_t* rx_buffer, size_t len) {
    uint8_t cmd = rx_buffer[2];
    if (cmd == 0x03) { // CMD_KILL_PID
        uint32_t pid = (rx_buffer[4] << 24) | (rx_buffer[5] << 16) | (rx_buffer[6] << 8) | rx_buffer[7];
        // Thực thi lệnh SSH Kill Task trên máy tính
    } else if (cmd == 0x04) { // CMD_RESTART_PID
        uint32_t pid = (rx_buffer[4] << 24) | (rx_buffer[5] << 16) | (rx_buffer[6] << 8) | rx_buffer[7];
        // Thực thi lệnh SSH Restart Task trên máy tính
    } else if (cmd == 0x06) { // CMD_WIFI_CONNECT
        char ssid[33] = {0};
        char pass[33] = {0};
        strncpy(ssid, (const char*)&rx_buffer[4], 32);
        strncpy(pass, (const char*)&rx_buffer[36], 32);
        // Kết nối mạng Wi-Fi mới
    }
}
