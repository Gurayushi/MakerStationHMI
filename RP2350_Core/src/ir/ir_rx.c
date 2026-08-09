#include "ir_rx.h"
#include "pico/stdlib.h"
#include "hardware/gpio.h"

void ir_rx_init(void) {
    gpio_init(IR_RX_PIN);
    gpio_set_dir(IR_RX_PIN, GPIO_IN);
    gpio_pull_up(IR_RX_PIN); // VS1838B ngõ ra cực thu hở (Active LOW)
}

bool ir_rx_capture_signal(uint32_t *out_durations, uint16_t *out_len, uint32_t timeout_ms) {
    uint32_t start_wait = to_ms_since_boot(get_absolute_time());
    
    // Đợi sườn xuống đầu tiên (Mắt thu VS1838B kéo LOW khi có tia hồng ngoại)
    while (gpio_get(IR_RX_PIN) == 1) {
        if (to_ms_since_boot(get_absolute_time()) - start_wait > timeout_ms) {
            return false; // Hết thời gian chờ mà không thấy remote bấm
        }
    }
    
    uint16_t idx = 0;
    uint32_t last_time = time_us_32();
    bool current_state = false; // 0 = LOW (Mark)
    
    while (idx < 512) {
        bool state = gpio_get(IR_RX_PIN);
        uint32_t now = time_us_32();
        
        if (state != current_state) {
            out_durations[idx++] = now - last_time;
            last_time = now;
            current_state = state;
        }
        
        // Nếu không đổi trạng thái quá 50ms -> Kết thúc khung truyền
        if (now - last_time > 50000) {
            out_durations[idx++] = 50000;
            break;
        }
    }
    
    *out_len = idx;
    return (idx > 4);
}
