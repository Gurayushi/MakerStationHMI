#include "spi_bridge.h"

RP2350SPIBridge SPIBridge;

RP2350SPIBridge::RP2350SPIBridge() : m_initialized(false) {}

void RP2350SPIBridge::begin() {
    if (m_initialized) return;

    // 1. Khởi tạo ngoại vi phần cứng SPI0 Master tốc độ 25MHz
    spi_init(RP_SPI_INST, RP_SPI_BAUDRATE);
    gpio_set_function(RP_PIN_SCK, GPIO_FUNC_SPI);
    gpio_set_function(RP_PIN_MOSI, GPIO_FUNC_SPI);
    gpio_set_function(RP_PIN_MISO, GPIO_FUNC_SPI);

    // 2. Chân Chip Select (CSn) điều khiển thủ công bằng phần mềm
    gpio_init(RP_PIN_CS);
    gpio_set_dir(RP_PIN_CS, GPIO_OUT);
    deselect();

    // 3. Chân Handshake IRQ từ ESP32-C5 (Active LOW)
    gpio_init(RP_PIN_ESP_IRQ);
    gpio_set_dir(RP_PIN_ESP_IRQ, GPIO_IN);
    gpio_pull_up(RP_PIN_ESP_IRQ);

    // Cấu hình SPI Mode 0 (CPOL=0, CPHA=0, 8-bit Data)
    spi_set_format(RP_SPI_INST, 8, SPI_CPOL_0, SPI_CPHA_0, SPI_MSB_FIRST);

    m_initialized = true;
}

void RP2350SPIBridge::select() {
    gpio_put(RP_PIN_CS, 0);
    delayMicroseconds(1);
}

void RP2350SPIBridge::deselect() {
    gpio_put(RP_PIN_CS, 1);
    delayMicroseconds(1);
}

bool RP2350SPIBridge::isDataReady() {
    // Chân IRQ kéo xuống mức LOW nghĩa là ESP32-C5 có dữ liệu mới sẵn sàng
    return (gpio_get(RP_PIN_ESP_IRQ) == 0);
}

uint16_t RP2350SPIBridge::calculateCRC16(const uint8_t* data, size_t len) {
    uint16_t crc = 0xFFFF;
    for (size_t i = 0; i < len; ++i) {
        crc ^= (uint16_t)data[i];
        for (int b = 0; b < 8; ++b) {
            if (crc & 0x0001) crc = (crc >> 1) ^ 0xA001;
            else crc >>= 1;
        }
    }
    return crc;
}

bool RP2350SPIBridge::fetchTelemetry(SystemTelemetryPacket* outPacket) {
    if (!m_initialized || !outPacket) return false;

    uint8_t tx_frame[sizeof(SystemTelemetryPacket) + 6];
    uint8_t rx_frame[sizeof(SystemTelemetryPacket) + 6];
    memset(tx_frame, 0, sizeof(tx_frame));
    memset(rx_frame, 0, sizeof(rx_frame));

    // Đóng gói Header yêu cầu lấy Telemetry
    tx_frame[0] = 0x5A;
    tx_frame[1] = 0xA5;
    tx_frame[2] = CMD_POLL_TELEMETRY;
    tx_frame[3] = sizeof(SystemTelemetryPacket);

    select();
    // Thực hiện trao đổi Song Công Toàn Phần (Full-Duplex SPI) trong 1 lần gọi
    spi_write_read_blocking(RP_SPI_INST, tx_frame, rx_frame, sizeof(tx_frame));
    deselect();

    // Kiểm tra tính toàn vẹn của gói tin phản hồi từ ESP32-C5
    if (rx_frame[0] == 0x5A && rx_frame[1] == 0xA5) {
        memcpy(outPacket, &rx_frame[4], sizeof(SystemTelemetryPacket));
        return true;
    }
    return false;
}

bool RP2350SPIBridge::sendKillProcess(uint32_t pid) {
    if (!m_initialized) return false;

    uint8_t tx_frame[8];
    uint8_t rx_frame[8];

    tx_frame[0] = 0x5A;
    tx_frame[1] = 0xA5;
    tx_frame[2] = CMD_KILL_PID;
    tx_frame[3] = 4; // Chiều dài payload 4 bytes
    tx_frame[4] = (uint8_t)(pid >> 24);
    tx_frame[5] = (uint8_t)(pid >> 16);
    tx_frame[6] = (uint8_t)(pid >> 8);
    tx_frame[7] = (uint8_t)(pid & 0xFF);

    select();
    spi_write_read_blocking(RP_SPI_INST, tx_frame, rx_frame, sizeof(tx_frame));
    deselect();

    return true;
}

bool RP2350SPIBridge::sendRestartProcess(uint32_t pid) {
    if (!m_initialized) return false;

    uint8_t tx_frame[8];
    uint8_t rx_frame[8];

    tx_frame[0] = 0x5A;
    tx_frame[1] = 0xA5;
    tx_frame[2] = CMD_RESTART_PID;
    tx_frame[3] = 4;
    tx_frame[4] = (uint8_t)(pid >> 24);
    tx_frame[5] = (uint8_t)(pid >> 16);
    tx_frame[6] = (uint8_t)(pid >> 8);
    tx_frame[7] = (uint8_t)(pid & 0xFF);

    select();
    spi_write_read_blocking(RP_SPI_INST, tx_frame, rx_frame, sizeof(tx_frame));
    deselect();

    return true;
}

bool RP2350SPIBridge::sendWiFiCredentials(const char* ssid, const char* password) {
    if (!m_initialized || !ssid) return false;

    uint8_t tx_frame[68];
    uint8_t rx_frame[68];
    memset(tx_frame, 0, sizeof(tx_frame));

    tx_frame[0] = 0x5A;
    tx_frame[1] = 0xA5;
    tx_frame[2] = CMD_WIFI_CONNECT;
    tx_frame[3] = 64; // 32 bytes SSID + 32 bytes PASS

    strncpy((char*)&tx_frame[4], ssid, 31);
    if (password) {
        strncpy((char*)&tx_frame[36], password, 31);
    }

    select();
    spi_write_read_blocking(RP_SPI_INST, tx_frame, rx_frame, sizeof(tx_frame));
    deselect();

    return true;
}
