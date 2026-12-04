// Test chạy trên PC cho phần logic không phụ thuộc phần cứng.
// Build: zig c++ -std=c++17 -I shared -I ESP32_C5_Net/src -I RP2350_Core/src/ui \
//        tests/test_host.cpp ESP32_C5_Net/src/soldering/solder_logic.cpp RP2350_Core/src/ui/dwin_hmi.c -o test_host
#include <cstdio>
#include <cstdlib>
#include <vector>
#include "soldering/solder_logic.h"
#include "dwin_hmi.h"

static int g_fail = 0;
#define CHECK(c) do { if (!(c)) { printf("FAIL %s:%d  %s\n", __FILE__, __LINE__, #c); g_fail++; } } while (0)

// Chạy n chu kỳ 250 ms với nhiệt độ cố định
static uint32_t run(SolderLogic& s, uint32_t t, int n, float temp, bool ok = true) {
    for (int i = 0; i < n; i++, t += 250) s.step({t, ok, temp, false});
    return t;
}

static void test_standby_wake_keeps_target() {
    SolderLogic s; uint32_t t = 1000;
    s.setTarget(330, t);
    t = run(s, t, (int)(SolderLogic::STANDBY_AFTER_MS / 250) + 8, 330);
    CHECK(s.state() == MS_SOLDER_STANDBY);
    CHECK(s.effectiveTarget(t) == SolderLogic::STANDBY_C);
    s.step({t, true, 200, true});                     // Cầm tay hàn lên
    CHECK(s.state() == MS_SOLDER_HEATING);
    CHECK(s.effectiveTarget(t) == 330);                // Không bị kẹt ở 200
    CHECK(s.userTarget() == 330);
}

static void test_boost_restores() {
    SolderLogic s; uint32_t t = 1000;
    s.setTarget(300, t);
    s.boost(t);
    CHECK(s.effectiveTarget(t) == 350);
    t = run(s, t, (int)(SolderLogic::BOOST_MS / 250) + 4, 340);
    CHECK(s.effectiveTarget(t) == 300);
    s.setTarget(430, t); s.boost(t);
    CHECK(s.state() == MS_SOLDER_HEATING);              // Tải nặng sát target 100% lâu: không được báo lỗi cảm biến
    CHECK(s.effectiveTarget(t) == SolderLogic::MAX_C);   // Kẹp ở 450
}

static void test_sensor_fault_latches() {
    SolderLogic s; uint32_t t = 1000;
    s.setTarget(300, t);
    CHECK(s.step({t, false, 0, false}) == 0);
    CHECK(s.state() == MS_SOLDER_ERROR_SENSOR);
    t = run(s, t + 250, 4, 25);                        // Cảm biến tốt lại vẫn giữ lỗi
    CHECK(s.state() == MS_SOLDER_ERROR_SENSOR);
    s.setTarget(320, t);                               // Đổi nhiệt độ không xóa lỗi
    CHECK(s.state() == MS_SOLDER_ERROR_SENSOR);
    s.setHeater(true, t);                              // Chỉ bật lại mới xóa
    CHECK(s.state() == MS_SOLDER_HEATING);
}

static void test_sensor_fault_ignored_when_off() {
    SolderLogic s;
    CHECK(s.step({1000, false, 0, false}) == 0);
    CHECK(s.state() == MS_SOLDER_OFF);
}

static void test_runaway() {
    SolderLogic s; uint32_t t = 1000;
    s.setTarget(450, t);
    CHECK(s.step({t, true, 490, false}) == 0);
    CHECK(s.state() == MS_SOLDER_THERMAL_RUNAWAY);
}

static void test_no_rise() {
    SolderLogic s; uint32_t t = 1000;
    s.setTarget(350, t);
    CHECK(s.step({t, true, 25, false}) == 100);
    t = run(s, t + 250, (int)(SolderLogic::NO_RISE_MS / 250) + 2, 30);  // Cấp 100% mà chỉ tăng 5 °C
    CHECK(s.state() == MS_SOLDER_ERROR_SENSOR);

    SolderLogic ok; t = 1000;                          // Nhiệt tăng bình thường thì không báo lỗi
    ok.setTarget(350, t);
    for (int i = 0; i < 80; i++, t += 250) ok.step({t, true, 25.0f + i * 2.0f, false});
    CHECK(ok.state() == MS_SOLDER_HEATING);
}

static void test_off_is_zero() {
    SolderLogic s;
    CHECK(s.step({1000, true, 25, false}) == 0);
    s.setTarget(300, 1000);
    s.setHeater(false, 1000);
    CHECK(s.step({1250, true, 25, false}) == 0);
}

// ---- DWIN parser ----
static std::vector<std::pair<uint16_t, uint16_t>> g_touch;
static void onTouch(uint16_t vp, uint16_t v) { g_touch.push_back({vp, v}); }
extern "C" void dwin_platform_uart_write(const uint8_t*, size_t) {}
static void feed(std::vector<uint8_t> b) { for (uint8_t x : b) dwin_process_rx_byte(x); }

static void test_dwin_parser() {
    dwin_register_touch_callback(onTouch);
    feed({0x5A, 0xA5, 0x03, 0x82, 0x4F, 0x4B});                       // ACK của lệnh ghi: bỏ qua
    CHECK(g_touch.empty());
    feed({0x5A, 0xA5, 0x06, 0x83, 0x03, 0x30, 0x01, 0x00, 0x01});     // Nút preset 250
    CHECK(g_touch.size() == 1 && g_touch[0].first == 0x0330 && g_touch[0].second == 1);
    // Khung 0x83 dài (nhiều word) rồi tới khung khác: không được kẹt
    feed({0x5A, 0xA5, 0x0A, 0x83, 0x03, 0x02, 0x03, 0x01, 0x5E, 0, 0, 0, 0});
    feed({0x5A, 0xA5, 0x06, 0x83, 0x03, 0x38, 0x01, 0x00, 0x01});
    CHECK(g_touch.size() == 3 && g_touch[1].first == 0x0302 && g_touch[1].second == 350);
    CHECK(g_touch[2].first == 0x0338);
    // Rác + 5A 5A A5 vẫn bắt được khung
    feed({0x00, 0x5A, 0x5A, 0xA5, 0x06, 0x83, 0x02, 0x20, 0x01, 0x00, 0x01});
    CHECK(g_touch.size() == 4 && g_touch[3].first == 0x0220);
}

int main() {
    test_standby_wake_keeps_target();
    test_boost_restores();
    test_sensor_fault_latches();
    test_sensor_fault_ignored_when_off();
    test_runaway();
    test_no_rise();
    test_off_is_zero();
    test_dwin_parser();
    if (g_fail) { printf("%d FAILED\n", g_fail); return 1; }
    printf("ALL OK\n");
    return 0;
}
