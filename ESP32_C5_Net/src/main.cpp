// ESP32-C5: điều phối các module và trao đổi với RP2350 qua SPI slave.
// Trạm hàn chạy trong task riêng (goot_station.cpp), không phụ thuộc tốc độ loop() này.
#include <Arduino.h>
#include "makerstation_protocol.h"
#include "comm/spi_slave_bridge.h"
#include "sensors/i2c_sensors.h"
#include "encoder/rotary_encoder.h"
#include "ir/esp32_ir_rmt.h"
#include "wifi_manager/wifi_manager.h"
#include "soldering/goot_station.h"

static constexpr int KNOB_STEP_C = 5;  // Mỗi nấc núm = 5 °C

static uint8_t s_buttonSeq = 0;
static uint8_t s_lastButton = MS_BTN_NONE;

static void handleCommand(const MsCommand& c) {
    switch (c.cmd) {
        case MS_CMD_SOLDER_SET_TARGET: {
            uint16_t t;
            memcpy(&t, c.payload, sizeof(t));
            Solder.requestTarget(t);
            break;
        }
        case MS_CMD_SOLDER_HEATER: Solder.requestHeater(c.payload[0] != 0); break;
        case MS_CMD_SOLDER_BOOST:  Solder.requestBoost(); break;
        case MS_CMD_WIFI_SCAN:     WiFiMgr.triggerScan(); break;
        case MS_CMD_WIFI_CONNECT: {
            MsWifiCredentials cred;
            memcpy(&cred, c.payload, sizeof(cred));
            cred.ssid[sizeof(cred.ssid) - 1] = 0;   // Dữ liệu từ bus: luôn tự kết thúc chuỗi
            cred.pass[sizeof(cred.pass) - 1] = 0;
            if (cred.ssid[0]) WiFiMgr.connectNewNetwork(cred.ssid, cred.pass);
            break;
        }
        case MS_CMD_KILL_PID:
        case MS_CMD_RESTART_PID:
            // Chưa có SSH client: không làm gì thay vì giả vờ đã kill
            Serial.printf("[SPI] Lenh 0x%02X bo qua: chua co SSH client\n", c.cmd);
            break;
        default: break;
    }
}

// Núm EC11 điều khiển trạm hàn tại chỗ: xoay = ±5 °C, click = bật/tắt, giữ = boost
static void handleKnob() {
    static int16_t lastDetents = 0;
    static int lastReq = -1;
    static uint32_t lastReqAt = 0;
    uint32_t now = millis();

    int16_t d = KnobEncoder.detents();
    int16_t delta = d - lastDetents;
    lastDetents = d;
    if (delta != 0) {
        // Xoay nhanh nhiều nấc trước khi task trạm hàn kịp áp dụng: cộng tiếp từ lần yêu cầu trước
        int base = (lastReq >= 0 && now - lastReqAt < 500) ? lastReq : Solder.status().user_target_c;
        int target = constrain(base + delta * KNOB_STEP_C, (int)SolderLogic::MIN_C, (int)SolderLogic::MAX_C);
        Solder.requestTarget(target);
        lastReq = target;
        lastReqAt = now;
    }

    MsButtonEvent e = KnobEncoder.takeButtonEvent();
    if (e == MS_BTN_NONE) return;
    s_buttonSeq++;
    s_lastButton = e;
    if (e == MS_BTN_CLICK) {
        MsSolderState st = Solder.status().state;
        Solder.requestHeater(!(st == MS_SOLDER_HEATING || st == MS_SOLDER_STANDBY));
    } else if (e == MS_BTN_HOLD) {
        Solder.requestBoost();
    }
}

static void publishTelemetry() {
    MsTelemetry t = {};
    t.wifi_state = WiFiMgr.getState();
    t.wifi_rssi = WiFiMgr.getRSSI();
    strlcpy(t.wifi_ssid, WiFiMgr.getCurrentSSID().c_str(), sizeof(t.wifi_ssid));
    strlcpy(t.ip_addr, WiFiMgr.getCurrentIP().c_str(), sizeof(t.ip_addr));

    t.encoder_total = KnobEncoder.detents();
    t.button_seq = s_buttonSeq;
    t.button_event = s_lastButton;

    DMMReadings dmm = SensorHub.getDMMReadings();
    if (dmm.voltage_ok) {
        t.sensor_flags |= MS_SENSOR_ADS1115;
        t.dmm_voltage_x100 = (uint16_t)(dmm.voltage_dc * 100.0f + 0.5f);
    }
    if (dmm.current_ok) {
        t.sensor_flags |= MS_SENSOR_INA226;
        t.dmm_current_x100 = (uint16_t)(dmm.current_dc * 100.0f + 0.5f);
        t.dmm_power_x10 = (uint16_t)(dmm.power_watts * 10.0f + 0.5f);
    }
    EnvironmentReadings env = SensorHub.getEnvironmentReadings();
    if (env.ok) {
        t.sensor_flags |= MS_SENSOR_SHT31;
        t.env_temp_x10 = (int16_t)lroundf(env.temperature_c * 10.0f);
        t.env_humidity_x10 = (uint16_t)lroundf(env.humidity_rh * 10.0f);
    }

    SolderStatus s = Solder.status();
    t.solder_temp_c = s.temp_c;
    t.solder_target_c = s.user_target_c;
    t.solder_power_pct = s.power_pct;
    t.solder_state = s.state;

    SPISlaveBridge.setTelemetry(t);
}

void setup() {
    Serial.begin(115200);
    Solder.begin();          // Đầu tiên: kéo chân heater về LOW càng sớm càng tốt
    SensorHub.begin();
    KnobEncoder.begin();
    ESPIRHub.begin();
    WiFiMgr.begin();
    publishTelemetry();
    SPISlaveBridge.begin();
}

void loop() {
    SensorHub.loop();
    KnobEncoder.loop();
    WiFiMgr.loop();
    handleKnob();

    MsCommand cmd;
    if (SPISlaveBridge.poll(&cmd)) handleCommand(cmd);

    static uint32_t lastPublish = 0;
    if (millis() - lastPublish >= MS_POLL_MS) {
        lastPublish = millis();
        publishTelemetry();
    }
    delay(1);  // Nhường CPU cho task Wi-Fi/IDLE trên chip lõi đơn
}
