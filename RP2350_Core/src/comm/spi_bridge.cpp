#include "spi_bridge.h"
#include <SPI.h>

RP2350SPIBridge SPIBridge;

static uint8_t s_tx[MS_FRAME_LEN];
static uint8_t s_rx[MS_FRAME_LEN];

void RP2350SPIBridge::begin() {
    SPI.setSCK(RP_PIN_SCK);
    SPI.setTX(RP_PIN_MOSI);
    SPI.setRX(RP_PIN_MISO);
    SPI.begin(false);  // CS điều khiển bằng tay
    pinMode(RP_PIN_CS, OUTPUT);
    digitalWrite(RP_PIN_CS, HIGH);
}

bool RP2350SPIBridge::exchange(uint8_t cmd, const void* payload, size_t len, MsTelemetry* out) {
    if (len > MS_PAYLOAD_LEN) return false;
    ms_frame_build(s_tx, cmd, payload, len);

    SPI.beginTransaction(SPISettings(MS_SPI_HZ, MSBFIRST, SPI_MODE0));
    digitalWrite(RP_PIN_CS, LOW);
    delayMicroseconds(2);
    SPI.transfer(s_tx, s_rx, MS_FRAME_LEN);
    digitalWrite(RP_PIN_CS, HIGH);
    SPI.endTransaction();

    if (!ms_frame_valid(s_rx) || s_rx[2] != MS_CMD_POLL) return false;
    memcpy(out, &s_rx[4], sizeof(MsTelemetry));
    return true;
}
