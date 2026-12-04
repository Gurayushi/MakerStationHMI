// RP2350 (board Pico 2, Arduino-Pico)
//  - Core 0: dành cho scope (PIO/DMA) và DDS. CHƯA TRIỂN KHAI, hiện chỉ nháy LED.
//  - Core 1: màn hình DWIN (UART0) + SPI master sang ESP32-C5.
// Trạm hàn Goot chạy trên ESP32-C5; RP2350 chỉ gửi lệnh và hiển thị.
#include <Arduino.h>
#include "makerstation_protocol.h"
#include "comm/spi_bridge.h"
#include "ui/dwin_hmi.h"

#define DWIN_TX_PIN   0
#define DWIN_RX_PIN   1
#define CONT_IN_PIN   27   // Ngõ ra DO của module LM393 thông mạch (cấp 3.3 V; GP27 là chân ADC, không chịu 5 V)

enum DmmMode : uint8_t { DMM_VDC, DMM_VAC, DMM_RES, DMM_CONT };

// Chỉ Core 1 dùng các biến dưới đây
static MsTelemetry s_tel = {};
static uint32_t s_telOkAt = 0;
static bool s_telEver = false;
static DmmMode s_dmmMode = DMM_VDC;

// Một ô lệnh chờ gửi ở lượt SPI kế tiếp (<= 50 ms).
// shortcut: bấm 2 nút trong cùng 50 ms thì chỉ lệnh sau được gửi; đủ cho thao tác tay, cần hàng đợi nếu có macro tự động.
static uint8_t s_pendingCmd = MS_CMD_POLL;
static uint8_t s_pendingPayload[4];
static size_t  s_pendingLen = 0;

static void queueCommand(uint8_t cmd, const void* payload, size_t len) {
    s_pendingCmd = cmd;
    s_pendingLen = len;
    if (len) memcpy(s_pendingPayload, payload, len);
}

static void setSolderTarget(uint16_t c) {
    queueCommand(MS_CMD_SOLDER_SET_TARGET, &c, sizeof(c));
}

extern "C" void dwin_platform_uart_write(const uint8_t* data, size_t len) {
    Serial1.write(data, len);
}

static void onTouch(uint16_t vp, uint16_t value) {
    switch (vp) {
        case DWIN_TOUCH_SOLDER_PRESET_250: setSolderTarget(250); break;
        case DWIN_TOUCH_SOLDER_PRESET_300: setSolderTarget(300); break;
        case DWIN_TOUCH_SOLDER_PRESET_350: setSolderTarget(350); break;
        case DWIN_TOUCH_SOLDER_PRESET_400: setSolderTarget(400); break;
        case DWIN_VP_GOOT_T_SET:           setSolderTarget(value); break;   // Nút ±5 °C gửi giá trị mới
        case DWIN_TOUCH_SOLDER_BOOST:      queueCommand(MS_CMD_SOLDER_BOOST, nullptr, 0); break;
        case DWIN_TOUCH_DMM_VDC:  s_dmmMode = DMM_VDC; break;
        case DWIN_TOUCH_DMM_VAC:  s_dmmMode = DMM_VAC; break;
        case DWIN_TOUCH_DMM_RES:  s_dmmMode = DMM_RES; break;
        case DWIN_TOUCH_DMM_CONT: s_dmmMode = DMM_CONT; break;
        case DWIN_TOUCH_TASK_KILL:
        case DWIN_TOUCH_TASK_RESTART:
            // Giao diện chưa có chỗ chọn tiến trình (PID). Không gửi lệnh để tránh kill nhầm.
            break;
        default: break;  // Scope Run/Stop, Auto: scope chưa triển khai
    }
}

static void renderDwin() {
    bool link = s_telEver && (millis() - s_telOkAt < 1000);

    // Trạm hàn
    dwin_write_vp_s16(DWIN_VP_GOOT_T_ACT, link ? s_tel.solder_temp_c : 0);
    if (link) dwin_write_vp_u16(DWIN_VP_GOOT_T_SET, s_tel.solder_target_c);
    dwin_write_vp_u16(DWIN_VP_GOOT_POWER_PCT, link ? s_tel.solder_power_pct : 0);

    // DMM: chỉ V DC (ADS1115) và thông mạch (LM393) có phần cứng/firmware
    uint16_t value = 0;
    const char* unit;
    switch (s_dmmMode) {
        case DMM_VDC:
            if (link && (s_tel.sensor_flags & MS_SENSOR_ADS1115)) { value = s_tel.dmm_voltage_x100; unit = "V DC"; }
            else unit = link ? "V DC: no ADS1115" : "NO LINK ESP32";
            break;
        case DMM_CONT:
            unit = digitalRead(CONT_IN_PIN) == LOW ? "CONT: BEEP" : "CONT: OPEN";
            break;
        case DMM_VAC: unit = "V AC: chua co"; break;
        default:      unit = "OHM: chua co"; break;
    }
    dwin_write_vp_u16(DWIN_VP_DMM_VALUE, value);
    dwin_write_string(DWIN_VP_DMM_UNIT, unit);

    // Nhiệt độ phòng (SHT31) hiển thị ở ô nhiệt độ trên Dashboard
    if (link && (s_tel.sensor_flags & MS_SENSOR_SHT31)) dwin_write_vp_s16(DWIN_VP_WEATHER_TEMP_C, s_tel.env_temp_x10);

    dwin_write_vp_s16(DWIN_VP_RP2350_TEMP_C, (int16_t)lroundf(analogReadTemp() * 10.0f));
}

// ---------------- Core 0 ----------------
void setup() {
    pinMode(LED_BUILTIN, OUTPUT);
}

void loop() {
    digitalWrite(LED_BUILTIN, (millis() / 500) & 1);  // Nhịp tim 1 Hz
    delay(10);
}

// ---------------- Core 1 ----------------
void setup1() {
    Serial1.setTX(DWIN_TX_PIN);
    Serial1.setRX(DWIN_RX_PIN);
    Serial1.setFIFOSize(256);
    Serial1.begin(DWIN_DEFAULT_BAUD_RATE);
    pinMode(CONT_IN_PIN, INPUT);
    dwin_register_touch_callback(onTouch);
    SPIBridge.begin();
}

void loop1() {
    while (Serial1.available()) dwin_process_rx_byte((uint8_t)Serial1.read());  // Không bao giờ chờ byte

    uint32_t now = millis();
    static uint32_t lastPoll = 0, lastRender = 0;

    if (now - lastPoll >= MS_POLL_MS) {
        lastPoll = now;
        MsTelemetry t;
        if (SPIBridge.exchange(s_pendingCmd, s_pendingPayload, s_pendingLen, &t)) {
            s_tel = t;
            s_telOkAt = now;
            s_telEver = true;
        }
        s_pendingCmd = MS_CMD_POLL;  // Lệnh đã nằm trên dây; ESP32 tự kiểm CRC trước khi làm
        s_pendingLen = 0;
    }

    if (now - lastRender >= 100) {
        lastRender = now;
        renderDwin();
    }
}
