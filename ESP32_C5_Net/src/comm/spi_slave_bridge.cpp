#include "spi_slave_bridge.h"

ESP32C5SPISlave SPISlaveBridge;

// Bộ đệm DMA phải tĩnh, căn word và giữ nguyên trong lúc transaction đang chờ trong hàng đợi
WORD_ALIGNED_ATTR static uint8_t s_tx[MS_FRAME_LEN];
WORD_ALIGNED_ATTR static uint8_t s_rx[MS_FRAME_LEN];

void ESP32C5SPISlave::begin() {
    spi_bus_config_t bus = {};
    bus.mosi_io_num = C5_PIN_MOSI;
    bus.miso_io_num = C5_PIN_MISO;
    bus.sclk_io_num = C5_PIN_SCK;
    bus.quadwp_io_num = -1;
    bus.quadhd_io_num = -1;
    bus.max_transfer_sz = MS_FRAME_LEN;

    spi_slave_interface_config_t slv = {};
    slv.mode = 0;
    slv.spics_io_num = C5_PIN_CS;
    slv.queue_size = 1;

    ESP_ERROR_CHECK(spi_slave_initialize(SPI2_HOST, &bus, &slv, SPI_DMA_CH_AUTO));
    queue();
}

void ESP32C5SPISlave::setTelemetry(const MsTelemetry& t) {
    m_telemetry = t;
}

void ESP32C5SPISlave::queue() {
    ms_frame_build(s_tx, MS_CMD_POLL, &m_telemetry, sizeof(m_telemetry));
    memset(s_rx, 0, sizeof(s_rx));
    m_trans = {};
    m_trans.length = MS_FRAME_LEN * 8;
    m_trans.tx_buffer = s_tx;
    m_trans.rx_buffer = s_rx;
    m_queued = (spi_slave_queue_trans(SPI2_HOST, &m_trans, 0) == ESP_OK);
}

bool ESP32C5SPISlave::poll(MsCommand* out) {
    if (!m_queued) { queue(); return false; }

    spi_slave_transaction_t* done = nullptr;
    if (spi_slave_get_trans_result(SPI2_HOST, &done, 0) != ESP_OK) return false;

    // Chép lệnh ra trước khi xếp transaction mới (queue() xóa s_rx)
    bool got = ms_frame_valid(s_rx) && s_rx[2] != MS_CMD_POLL;
    if (got && out) {
        out->cmd = s_rx[2];
        memcpy(out->payload, &s_rx[4], MS_PAYLOAD_LEN);
    }
    queue();  // Luôn có sẵn một transaction chờ để lượt hỏi sau của RP2350 không bị mất
    return got;
}
