#pragma once

#include <stdint.h>
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

// Chân GPIO nối vào mắt thu hồng ngoại VS1838B
#define IR_RX_PIN 23

void ir_rx_init(void);
// Lắng nghe và ghi lại chuỗi xung học lệnh (micro-giây), trả về true nếu bắt được tín hiệu
bool ir_rx_capture_signal(uint32_t *out_durations, uint16_t *out_len, uint32_t timeout_ms);

#ifdef __cplusplus
}
#endif
