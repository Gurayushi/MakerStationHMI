// Giao thức SPI dùng chung RP2350 (master) <-> ESP32-C5 (slave).
// File DUY NHẤT định nghĩa gói tin: cả hai firmware include file này qua build_flags -I../shared.
#pragma once

#include <stdint.h>
#include <stddef.h>
#include <string.h>

#define MS_SPI_HZ        10000000u  // 10 MHz: gói ~350 byte mất ~0.3 ms, dư biên độ timing cho slave
#define MS_POLL_MS       50u        // RP2350 hỏi ESP32 mỗi 50 ms (không dùng dây IRQ)

enum MsCmd : uint8_t {
    MS_CMD_POLL              = 0x02, // Không có lệnh, chỉ lấy telemetry
    MS_CMD_KILL_PID          = 0x03, // payload: uint32_t pid
    MS_CMD_RESTART_PID       = 0x04, // payload: uint32_t pid
    MS_CMD_WIFI_SCAN         = 0x05,
    MS_CMD_WIFI_CONNECT      = 0x06, // payload: MsWifiCredentials
    MS_CMD_SOLDER_SET_TARGET = 0x10, // payload: uint16_t °C
    MS_CMD_SOLDER_HEATER     = 0x11, // payload: uint8_t 0/1
    MS_CMD_SOLDER_BOOST      = 0x12,
};

enum MsWifiState : uint8_t { MS_WIFI_DISCONNECTED = 0, MS_WIFI_CONNECTING = 1, MS_WIFI_CONNECTED = 2 };

enum MsSolderState : uint8_t {
    MS_SOLDER_OFF = 0, MS_SOLDER_HEATING, MS_SOLDER_STANDBY, MS_SOLDER_SLEEP,
    MS_SOLDER_ERROR_SENSOR, MS_SOLDER_THERMAL_RUNAWAY,
};

// Bit trong MsTelemetry::sensor_flags: cảm biến có mặt và số đo hợp lệ
#define MS_SENSOR_ADS1115 0x01
#define MS_SENSOR_INA226  0x02
#define MS_SENSOR_SHT31   0x04

enum MsButtonEvent : uint8_t { MS_BTN_NONE = 0, MS_BTN_CLICK = 1, MS_BTN_DOUBLE = 2, MS_BTN_HOLD = 3 };

#pragma pack(push, 1)
struct MsProcessItem {
    uint32_t pid;
    char     name[16];
    uint8_t  cpu_pct;
    uint16_t ram_mb;
};

struct MsWifiCredentials {
    char ssid[33];
    char pass[65];
};

struct MsTelemetry {
    uint8_t  wifi_state;            // MsWifiState
    int8_t   wifi_rssi;
    char     wifi_ssid[33];
    char     ip_addr[16];

    // Núm EC11: bộ đếm CỘNG DỒN. Bên nhận tự lấy hiệu so với lần trước,
    // nên gói bị mất hay bị gửi lặp cũng không làm cộng sai.
    int16_t  encoder_total;
    uint8_t  button_seq;            // Tăng 1 mỗi sự kiện nút
    uint8_t  button_event;          // MsButtonEvent của sự kiện mới nhất

    uint8_t  sensor_flags;          // MS_SENSOR_*
    uint16_t dmm_voltage_x100;      // 1205 = 12.05 V
    uint16_t dmm_current_x100;      // 185 = 1.85 A
    uint16_t dmm_power_x10;         // 223 = 22.3 W
    int16_t  env_temp_x10;          // 275 = 27.5 °C
    uint16_t env_humidity_x10;      // 620 = 62.0 %RH

    int16_t  solder_temp_c;
    uint16_t solder_target_c;       // Nhiệt độ NGƯỜI DÙNG đặt (nút ±5 trên màn cộng trực tiếp vào số này)
    uint8_t  solder_power_pct;
    uint8_t  solder_state;          // MsSolderState

    uint8_t  total_cpu_pct;         // Task Manager qua SSH (chưa có code SSH: luôn 0)
    uint8_t  total_ram_pct;
    uint8_t  task_count;
    MsProcessItem tasks[10];
};
#pragma pack(pop)

// Khung: [5A][A5][cmd][len][payload: MS_PAYLOAD_LEN byte][crc_lo][crc_hi], đệm thêm cho chẵn 4 byte (DMA).
#define MS_PAYLOAD_LEN  (sizeof(MsTelemetry))
#define MS_FRAME_RAW    (4 + MS_PAYLOAD_LEN + 2)
#define MS_FRAME_LEN    ((MS_FRAME_RAW + 3u) & ~3u)

static_assert(sizeof(MsProcessItem) == 23, "MsProcessItem layout changed");
static_assert(sizeof(MsWifiCredentials) <= MS_PAYLOAD_LEN, "payload too small for Wi-Fi credentials");

// CRC-16/MODBUS
static inline uint16_t ms_crc16(const uint8_t* data, size_t len) {
    uint16_t crc = 0xFFFF;
    for (size_t i = 0; i < len; ++i) {
        crc ^= data[i];
        for (int b = 0; b < 8; ++b) crc = (crc & 1) ? (uint16_t)((crc >> 1) ^ 0xA001) : (uint16_t)(crc >> 1);
    }
    return crc;
}

// Đóng gói khung vào buf (MS_FRAME_LEN byte). payload_len <= MS_PAYLOAD_LEN.
static inline void ms_frame_build(uint8_t* buf, uint8_t cmd, const void* payload, size_t payload_len) {
    memset(buf, 0, MS_FRAME_LEN);
    buf[0] = 0x5A; buf[1] = 0xA5; buf[2] = cmd; buf[3] = (uint8_t)payload_len;
    if (payload && payload_len) memcpy(&buf[4], payload, payload_len);
    uint16_t crc = ms_crc16(buf, 4 + MS_PAYLOAD_LEN);
    buf[4 + MS_PAYLOAD_LEN] = (uint8_t)(crc & 0xFF);
    buf[5 + MS_PAYLOAD_LEN] = (uint8_t)(crc >> 8);
}

// Trả về true nếu khung đúng magic + CRC. Khi đó cmd và payload nằm ở buf[2] và &buf[4].
static inline bool ms_frame_valid(const uint8_t* buf) {
    if (buf[0] != 0x5A || buf[1] != 0xA5) return false;
    uint16_t crc = (uint16_t)(buf[4 + MS_PAYLOAD_LEN] | (buf[5 + MS_PAYLOAD_LEN] << 8));
    return crc == ms_crc16(buf, 4 + MS_PAYLOAD_LEN);
}
