/**
 * @file dwin_hmi.h
 * @brief Driver DWIN DGUS II cho MakerStation_HMI.
 * Sinh từ dgus_project.json bởi mcp_dgus.py, đã sửa tay: tên macro hợp lệ, parser đúng khung 0x83.
 * Nếu sinh lại bằng generator cũ, các lỗi này sẽ quay lại (generator chưa được sửa).
 */

#ifndef DWIN_HMI_H
#define DWIN_HMI_H

#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

#define DWIN_DEFAULT_BAUD_RATE  921600   // Khớp dgus_project.json, Config.ini, T5L_CONFIG.BIN

// 1. PAGE IDENTIFIERS
#define DWIN_PAGE_DASHBOARD                0
#define DWIN_PAGE_OSCILLOSCOPE             1
#define DWIN_PAGE_MULTIMETER               2
#define DWIN_PAGE_GOOTSOLDER               3
#define DWIN_PAGE_SIGNALGEN                4
#define DWIN_PAGE_MACRODECK                5
#define DWIN_PAGE_DEVICEMGR                6
#define DWIN_PAGE_TASKMANAGER              7
#define DWIN_PAGE_SSHTERMINAL              8

// 2. VP HIỂN THỊ (display_widgets trong dgus_project.json)
#define DWIN_VP_NTP_TIME                   0x0010  // text
#define DWIN_VP_NTP_DATE                   0x0014  // text
#define DWIN_VP_WEATHER_TEMP_C             0x0020  // số, 1 chữ số thập phân
#define DWIN_VP_AIR_AQI_INDEX              0x0026
#define DWIN_VP_SYSTEM_TERMINAL_LOG        0x0098  // text
#define DWIN_VP_SCOPE_CH1_VPP_V            0x0100  // 2 chữ số thập phân
#define DWIN_VP_SCOPE_CH1_FREQ_KHZ         0x0104  // 1 chữ số thập phân
#define DWIN_VP_SCOPE_CH2_VPP_V            0x0110
#define DWIN_VP_DMM_VALUE                  0x0200  // 2 chữ số thập phân
#define DWIN_VP_DMM_UNIT                   0x0204  // text
#define DWIN_VP_GOOT_T_ACT                 0x0300
#define DWIN_VP_GOOT_T_SET                 0x0302  // Nút ±5 °C (incremental) cũng ghi vào VP này
#define DWIN_VP_GOOT_POWER_PCT             0x0310
#define DWIN_VP_GOOT_STABILITY_CURVE       0x0320
#define DWIN_VP_CORE0_CPU_USAGE_PCT        0x0710
#define DWIN_VP_RAM_USED_PCT               0x0712
#define DWIN_VP_RP2350_TEMP_C              0x0714  // 1 chữ số thập phân
#define DWIN_VP_TOP_10_TASKS_ARRAY         0x0720  // text
#define DWIN_VP_SSH_TERMINAL_MATRIX        0x0800  // text

// 3. VP NÚT BẤM (touch_controls kiểu return_key). Generator ghi giá trị phím = 1 cho mọi nút,
//    nên firmware phân biệt nút theo VP, không theo giá trị.
#define DWIN_TOUCH_SCOPE_RUN_STOP          0x0120
#define DWIN_TOUCH_SCOPE_AUTO              0x0122
#define DWIN_TOUCH_DMM_VDC                 0x0220
#define DWIN_TOUCH_DMM_VAC                 0x0222
#define DWIN_TOUCH_DMM_RES                 0x0224
#define DWIN_TOUCH_DMM_CONT                0x0226
#define DWIN_TOUCH_SOLDER_PRESET_250       0x0330
#define DWIN_TOUCH_SOLDER_PRESET_300       0x0332
#define DWIN_TOUCH_SOLDER_PRESET_350       0x0334
#define DWIN_TOUCH_SOLDER_PRESET_400       0x0336
#define DWIN_TOUCH_SOLDER_BOOST            0x0338
#define DWIN_TOUCH_TASK_KILL               0x07C0
#define DWIN_TOUCH_TASK_RESTART            0x07C2

// 4. API
void dwin_switch_page(uint16_t page_id);
void dwin_write_vp_u16(uint16_t vp_address, uint16_t value);
void dwin_write_vp_s16(uint16_t vp_address, int16_t value);
void dwin_write_vp_u32(uint16_t vp_address, uint32_t value);
void dwin_write_string(uint16_t vp_address, const char *str);
void dwin_process_rx_byte(uint8_t byte);

// Gọi khi màn hình tự gửi lên một biến (lệnh 0x83: chạm nút, nhập số). value = word dữ liệu đầu tiên.
typedef void (*dwin_touch_callback_t)(uint16_t vp_address, uint16_t value);
void dwin_register_touch_callback(dwin_touch_callback_t callback);

// Tầng UART do firmware cung cấp
void dwin_platform_uart_write(const uint8_t *data, size_t len);

#ifdef __cplusplus
}
#endif

#endif // DWIN_HMI_H
