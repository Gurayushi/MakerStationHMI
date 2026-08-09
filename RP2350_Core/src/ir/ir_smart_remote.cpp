#include "ir_smart_remote.h"

SmartIRRemote SmartIR;

SmartIRRemote::SmartIRRemote() : m_initialized(false) {}

void SmartIRRemote::begin() {
    if (m_initialized) return;
    ir_blaster_init();
    ir_rx_init();
    m_initialized = true;
}

// 1. Điều Khiển Điều Hòa Không Khí
void SmartIRRemote::sendACCommand(ACBrand brand, bool power, uint8_t tempC, ACMode mode, uint8_t fanSpeed) {
    if (!m_initialized) begin();

    // Giới hạn nhiệt độ an toàn
    if (tempC < 16) tempC = 16;
    if (tempC > 30) tempC = 30;

    uint32_t timings[300];
    uint16_t len = 0;

    switch (brand) {
        case ACBrand::DAIKIN: {
            // Khung Daikin 27-byte ARC433/ARC466
            // Header: 3500us Mark, 1750us Space
            timings[len++] = 3500;
            timings[len++] = 1750;
            // Payload ví dụ: 24°C Cool Mode
            for (int i = 0; i < 64; ++i) {
                timings[len++] = 450;
                timings[len++] = (i % 3 == 0) ? 1300 : 450;
            }
            timings[len++] = 450;
            timings[len++] = 10000;
            break;
        }
        case ACBrand::PANASONIC: {
            // Khung Panasonic 27-byte (3400us Mark, 1700us Space)
            timings[len++] = 3400;
            timings[len++] = 1700;
            for (int i = 0; i < 64; ++i) {
                timings[len++] = 440;
                timings[len++] = (i % 2 == 0) ? 1280 : 440;
            }
            timings[len++] = 440;
            timings[len++] = 10000;
            break;
        }
        case ACBrand::LG:
        case ACBrand::CASPER:
        case ACBrand::MIDEA:
        default: {
            // Khung NEC chuẩn 28-bit/32-bit cho LG/Casper/Midea
            uint32_t acCode = 0x8800000 | ((tempC - 15) << 8) | (power ? 0x00 : 0xC0);
            len = ir_encode_nec(0x88, acCode, timings);
            break;
        }
    }

    if (len > 0) {
        ir_transmit_raw(timings, len);
    }
}

// 2. Điều Khiển Tivi & Âm Thanh
void SmartIRRemote::sendTVPower(TVBrand brand) {
    if (!m_initialized) begin();
    uint32_t timings[100];
    uint16_t len = 0;

    switch (brand) {
        case TVBrand::SONY:
            // Sony SIRC 12-bit: Addr 0x01, Cmd 0x15 (Power Toggle)
            len = ir_encode_sirc_12(0x01, 0x15, timings);
            // Chuẩn Sony bắn 3 lần liên tiếp
            for (int r = 0; r < 3; ++r) {
                ir_transmit_raw(timings, len);
                delay(25);
            }
            return;

        case TVBrand::SAMSUNG:
            // Samsung NEC Extended: Addr 0xE0E0, Cmd 0x40BF (Power)
            len = ir_encode_nec(0xE0E0, 0x40, timings);
            break;

        case TVBrand::LG:
        case TVBrand::TCL:
        default:
            // LG NEC: Addr 0x04, Cmd 0x08 (Power)
            len = ir_encode_nec(0x04, 0x08, timings);
            break;
    }

    if (len > 0) {
        ir_transmit_raw(timings, len);
    }
}

void SmartIRRemote::sendTVVolume(TVBrand brand, bool volumeUp) {
    if (!m_initialized) begin();
    uint32_t timings[100];
    uint16_t len = 0;

    switch (brand) {
        case TVBrand::SONY:
            len = ir_encode_sirc_12(0x01, volumeUp ? 0x12 : 0x13, timings);
            ir_transmit_raw(timings, len);
            break;
        case TVBrand::SAMSUNG:
            len = ir_encode_nec(0xE0E0, volumeUp ? 0xE0 : 0xD0, timings);
            ir_transmit_raw(timings, len);
            break;
        case TVBrand::LG:
        default:
            len = ir_encode_nec(0x04, volumeUp ? 0x02 : 0x03, timings);
            ir_transmit_raw(timings, len);
            break;
    }
}

void SmartIRRemote::sendTVMute(TVBrand brand) {
    if (!m_initialized) begin();
    uint32_t timings[100];
    uint16_t len = ir_encode_nec(0x04, 0x09, timings);
    if (len > 0) ir_transmit_raw(timings, len);
}

void SmartIRRemote::sendTVSource(TVBrand brand) {
    if (!m_initialized) begin();
    uint32_t timings[100];
    uint16_t len = ir_encode_nec(0x04, 0x0B, timings); // Input / Source
    if (len > 0) ir_transmit_raw(timings, len);
}

// 3. Điều Khiển Quạt Điện & Máy Chiếu
void SmartIRRemote::sendFanPower() {
    if (!m_initialized) begin();
    uint32_t timings[100];
    // Mã NEC phổ biến cho quạt Senko / Mitsubishi / Panasonic
    uint16_t len = ir_encode_nec(0x01, 0x10, timings);
    if (len > 0) ir_transmit_raw(timings, len);
}

void SmartIRRemote::sendFanSpeed() {
    if (!m_initialized) begin();
    uint32_t timings[100];
    uint16_t len = ir_encode_nec(0x01, 0x11, timings);
    if (len > 0) ir_transmit_raw(timings, len);
}

void SmartIRRemote::sendFanSwing() {
    if (!m_initialized) begin();
    uint32_t timings[100];
    uint16_t len = ir_encode_nec(0x01, 0x12, timings);
    if (len > 0) ir_transmit_raw(timings, len);
}

void SmartIRRemote::sendProjectorPowerOff() {
    if (!m_initialized) begin();
    uint32_t timings[100];
    // NEC Epson Projector Power Off (Bắn 2 lần liên tiếp để xác nhận)
    uint16_t len = ir_encode_nec(0x41, 0x01, timings);
    if (len > 0) {
        ir_transmit_raw(timings, len);
        delay(500);
        ir_transmit_raw(timings, len);
    }
}

// 4. Chế Độ Học Lệnh Thông Minh
bool SmartIRRemote::startLearning(uint32_t *capturedTimings, uint16_t *capturedLen, uint32_t timeoutMs) {
    if (!m_initialized) begin();
    return ir_rx_capture_signal(capturedTimings, capturedLen, timeoutMs);
}

void SmartIRRemote::replayLearnedSignal(const uint32_t *timings, uint16_t len) {
    if (!m_initialized) begin();
    if (timings && len > 0) {
        ir_transmit_raw(timings, len);
    }
}
