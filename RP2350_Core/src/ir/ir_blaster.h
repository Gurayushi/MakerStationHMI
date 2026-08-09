#pragma once

#include "hardware/pio.h"
#include "pico/stdlib.h"
#include <stdint.h>
#include <stdio.h>
#include "ir_carrier.pio.h"
#include "ir_protocols.h"

// Chân GPIO xuất xung hồng ngoại (Nối vào bóng LED IR TX)
#define IR_TX_PIN 22

static PIO ir_pio = pio0;
static uint ir_sm = 0;
static uint ir_offset = 0;
static bool ir_initialized = false;

// Khởi tạo module phát hồng ngoại dùng PIO0 38kHz
static inline void ir_blaster_init() {
    if (ir_initialized) return;
    
    ir_pio = pio0;
    if (pio_can_add_program(ir_pio, &ir_carrier_program)) {
        ir_offset = pio_add_program(ir_pio, &ir_carrier_program);
    } else {
        ir_pio = pio1;
        if (pio_can_add_program(ir_pio, &ir_carrier_program)) {
            ir_offset = pio_add_program(ir_pio, &ir_carrier_program);
        } else {
            return;
        }
    }
    
    ir_sm = pio_claim_unused_sm(ir_pio, true);
    ir_carrier_program_init(ir_pio, ir_sm, ir_offset, IR_TX_PIN);
    ir_initialized = true;
}

// Bắn chuỗi xung thô chứa thời lượng các sườn xung bật/tắt (microseconds)
static inline void ir_transmit_raw(const uint32_t *data, uint16_t length) {
    if (!ir_initialized) {
        ir_blaster_init();
    }
    if (!ir_initialized) return;

    for (uint16_t i = 0; i < length; i++) {
        uint32_t us = data[i];
        // Đổi từ micro giây sang số lượng chu kỳ sóng mang 38kHz
        uint32_t cycles = (us * 38) / 1000;
        if (cycles == 0) cycles = 1;
        
        // Trạng thái: Chẵn = phát sóng mang (1), Lẻ = tắt (0)
        uint32_t state = (i % 2 == 0) ? 1 : 0;
        
        uint32_t pio_val = (cycles << 1) | state;
        pio_sm_put_blocking(ir_pio, ir_sm, pio_val);
    }
    
    // Khoảng nghỉ cuối cùng 2ms để LED tắt hẳn
    pio_sm_put_blocking(ir_pio, ir_sm, ((2000 * 38) / 1000) << 1 | 0);
}
