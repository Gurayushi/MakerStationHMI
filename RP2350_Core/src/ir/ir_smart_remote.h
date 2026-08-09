#pragma once

#include <Arduino.h>
#include "ir_blaster.h"
#include "ir_rx.h"
#include "ir_protocols.h"

enum class ACBrand {
    DAIKIN,
    PANASONIC,
    LG,
    CASPER,
    MIDEA,
    MITSUBISHI
};

enum class ACMode {
    COOL,
    DRY,
    FAN,
    HEAT,
    AUTO
};

enum class TVBrand {
    SONY,
    SAMSUNG,
    LG,
    TCL
};

class SmartIRRemote {
public:
    SmartIRRemote();
    void begin();

    // 1. Điều khiển Điều Hòa (Air Conditioner)
    void sendACCommand(ACBrand brand, bool power, uint8_t tempC, ACMode mode, uint8_t fanSpeed);

    // 2. Điều khiển Tivi & Thiết Bị Âm Thanh
    void sendTVPower(TVBrand brand);
    void sendTVVolume(TVBrand brand, bool volumeUp);
    void sendTVMute(TVBrand brand);
    void sendTVSource(TVBrand brand); // Đổi cổng HDMI/AV

    // 3. Điều khiển Quạt Điện & Máy Chiếu
    void sendFanPower();
    void sendFanSpeed();
    void sendFanSwing();
    void sendProjectorPowerOff(); // Tắt máy chiếu phòng lab

    // 4. Chế Độ Học Lệnh Thông Minh (IR Learning)
    bool startLearning(uint32_t *capturedTimings, uint16_t *capturedLen, uint32_t timeoutMs = 8000);
    void replayLearnedSignal(const uint32_t *timings, uint16_t len);

private:
    bool m_initialized;
};

extern SmartIRRemote SmartIR;
