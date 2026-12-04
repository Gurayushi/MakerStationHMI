#include "dwin_hmi.h"
#include <string.h>

static dwin_touch_callback_t g_touch_callback = NULL;

static void dwin_send_frame(uint8_t cmd, uint16_t vp, const uint8_t *payload, size_t payload_len) {
    uint8_t header[6] = {0x5A, 0xA5, (uint8_t)(3 + payload_len), cmd, (uint8_t)(vp >> 8), (uint8_t)(vp & 0xFF)};
    dwin_platform_uart_write(header, 6);
    if (payload && payload_len > 0) dwin_platform_uart_write(payload, payload_len);
}

void dwin_switch_page(uint16_t page_id) {
    // Thanh ghi hệ thống 0x0084: 5A 01 + số trang
    uint8_t data[4] = {0x5A, 0x01, (uint8_t)(page_id >> 8), (uint8_t)(page_id & 0xFF)};
    dwin_send_frame(0x82, 0x0084, data, 4);
}

void dwin_write_vp_u16(uint16_t vp_address, uint16_t value) {
    uint8_t data[2] = {(uint8_t)(value >> 8), (uint8_t)(value & 0xFF)};
    dwin_send_frame(0x82, vp_address, data, 2);
}

void dwin_write_vp_s16(uint16_t vp_address, int16_t value) {
    dwin_write_vp_u16(vp_address, (uint16_t)value);
}

void dwin_write_vp_u32(uint16_t vp_address, uint32_t value) {
    uint8_t data[4] = {(uint8_t)(value >> 24), (uint8_t)(value >> 16), (uint8_t)(value >> 8), (uint8_t)value};
    dwin_send_frame(0x82, vp_address, data, 4);
}

void dwin_write_string(uint16_t vp_address, const char *str) {
    if (!str) return;
    uint8_t buf[242];
    size_t len = strlen(str);
    if (len > 240) len = 240;
    memcpy(buf, str, len);
    buf[len++] = 0xFF;  // 0xFFFF kết thúc chuỗi: không còn sót ký tự của chuỗi dài hơn ghi trước đó
    buf[len++] = 0xFF;
    dwin_send_frame(0x82, vp_address, buf, len);
}

void dwin_register_touch_callback(dwin_touch_callback_t callback) {
    g_touch_callback = callback;
}

// Khung màn hình gửi lên: 5A A5 [LEN] [CMD] [VP_H] [VP_L] ... với LEN = số byte sau nó.
// Chỉ lệnh 0x83 mới là dữ liệu chạm: ... [số word] [D0_H] [D0_L] ...
// Lệnh 0x82 gửi lên là ACK "OK" (4F 4B) cho mỗi lần ghi -> bỏ qua.
void dwin_process_rx_byte(uint8_t byte) {
    static uint8_t state = 0;
    static uint8_t len = 0;
    static uint8_t got = 0;
    static uint8_t body[8];  // CMD, VP_H, VP_L, số word, D0_H, D0_L (phần dư không cần)

    switch (state) {
        case 0: if (byte == 0x5A) state = 1; break;
        case 1: state = (byte == 0xA5) ? 2 : (byte == 0x5A ? 1 : 0); break;
        case 2:
            len = byte;
            got = 0;
            state = (len >= 3) ? 3 : 0;
            break;
        case 3:
            if (got < sizeof(body)) body[got] = byte;
            if (++got >= len) {  // Đếm đủ LEN byte rồi mới quay về chờ khung mới, khung dài cỡ nào cũng không kẹt
                state = 0;
                if (body[0] == 0x83 && len >= 6 && g_touch_callback) {
                    uint16_t vp = (uint16_t)((body[1] << 8) | body[2]);
                    uint16_t value = (uint16_t)((body[4] << 8) | body[5]);
                    g_touch_callback(vp, value);
                }
            }
            break;
        default: state = 0; break;
    }
}
