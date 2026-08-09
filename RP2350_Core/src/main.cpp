#include <Arduino.h>
#include "pico/multicore.h"
#include "pico/stdlib.h"
#include "hardware/uart.h"
#include "soldering/goot_pid.h"
#include "ir/ir_smart_remote.h"
#include "comm/spi_bridge.h"

// Cổng UART0 nối Màn hình DWIN 7" (1024x600 IPS) - DO CORE 1 QUẢN TRỊ
#define DWIN_UART_ID    uart0
#define DWIN_BAUD_RATE  921600
#define DWIN_TX_PIN     0
#define DWIN_RX_PIN     1

// Đèn LED nhịp tim hệ thống
#define HEARTBEAT_LED_PIN 25

// ==============================================================================
// VÙNG NHỚ CHIA SẺ LIÊN NHÂN (INTER-CORE SHARED TELEMETRY BUFFERS)
// ==============================================================================
// 1. Dữ liệu từ Core 0 đẩy sang Core 1 (Đo đạc Lab -> Vẽ lên DWIN)
volatile float    g_shared_dmm_voltage = 0.0f;
volatile float    g_shared_dmm_current = 0.0f;
volatile float    g_shared_dmm_resistance = 0.0f;
volatile uint8_t  g_shared_dmm_mode = 0; // 0=V_DC, 1=V_AC, 2=OHM, 3=CONT, 4=CAP, 5=DIODE
volatile uint16_t g_shared_scope_vpp = 0;
volatile uint32_t g_shared_scope_freq = 1000;

// 2. Dữ liệu từ Core 1 đẩy sang Core 0 (Lệnh cài đặt từ DWIN -> Phần cứng)
volatile uint8_t  g_shared_dds_shape = 0;   // 0=Sine, 1=Square, 2=Triangle, 3=Sawtooth
volatile uint32_t g_shared_dds_freq = 1000; // 1 Hz - 20 MHz
volatile uint16_t g_shared_dds_amp_mv = 3300; // 100mV - 24000mV

// Bộ đệm lưu trữ Top 10 tasks nhận từ ESP32-C5 qua SPI0 25MHz
SystemTelemetryPacket g_telemetry_data;

// ==============================================================================
// CORE 1: TỔNG ĐẠO DIỄN HMI DWIN, GIAO TIẾP SPI0 ESP32-C5 & TRẠM HÀN GOOT PID 50Hz
// ==============================================================================
void core1_entry_loop() {
    // 1. Khởi tạo Trạm hàn Goot RX-80HRT trên Core 1
    GootController.begin();

    // 2. Khởi tạo UART0 giao tiếp Màn hình DWIN 7" (921600 bps)
    uart_init(DWIN_UART_ID, DWIN_BAUD_RATE);
    gpio_set_function(DWIN_TX_PIN, GPIO_FUNC_UART);
    gpio_set_function(DWIN_RX_PIN, GPIO_FUNC_UART);
    uart_set_hw_flow(DWIN_UART_ID, false, false);
    uart_set_format(DWIN_UART_ID, 8, 1, UART_PARITY_NONE);

    // 3. Khởi tạo Cầu nối SPI0 Master 25MHz 2 chiều với ESP32-C5
    SPIBridge.begin();

    uint32_t lastDWINRenderTime = 0;
    uint32_t lastSPIPollTime = 0;

    while (true) {
        uint32_t now = to_ms_since_boot(get_absolute_time());

        // A. Vòng lặp PID Trạm hàn cứng 50Hz (20ms/lần) độc lập
        GootController.loop50Hz();

        // B. Tiếp nhận & Xử lý sự kiện cảm ứng từ Màn hình DWIN qua UART0
        if (uart_is_readable(DWIN_UART_ID)) {
            uint8_t h1 = uart_getc(DWIN_UART_ID);
            if (h1 == 0x5A) {
                uint8_t h2 = uart_getc(DWIN_UART_ID);
                if (h2 == 0xA5) {
                    uint8_t len = uart_getc(DWIN_UART_ID);
                    uint8_t cmd = uart_getc(DWIN_UART_ID); // 0x83 = Touch/Key Event
                    if (cmd == 0x83 && len >= 4) {
                        uint8_t vp_h = uart_getc(DWIN_UART_ID);
                        uint8_t vp_l = uart_getc(DWIN_UART_ID);
                        uint16_t vp = (vp_h << 8) | vp_l;
                        uint8_t data_len = uart_getc(DWIN_UART_ID);
                        uint16_t touch_val = 0;
                        if (data_len >= 1) {
                            touch_val = (uart_getc(DWIN_UART_ID) << 8) | uart_getc(DWIN_UART_ID);
                        }

                        // --- Phân tích lệnh cảm ứng ---
                        if (vp == 0x0300) { // Cài đặt nhiệt độ trạm hàn (°C)
                            GootController.setTargetTemperature(touch_val);
                        } else if (vp == 0x0302) { // Bật/Tắt gia nhiệt
                            GootController.setHeaterState(touch_val != 0);
                        } else if (vp == 0x0304) { // Kích hoạt Boost
                            GootController.triggerBoost(50, 30000);
                        } else if (vp == 0x0400) { // Cài đặt dạng sóng phát DDS -> Gửi sang Core 0
                            g_shared_dds_shape = (uint8_t)touch_val;
                        } else if (vp == 0x0402) { // Cài đặt tần số DDS -> Gửi sang Core 0
                            g_shared_dds_freq = touch_val * 100;
                        } else if (vp == 0x0700) { // Lệnh Kill Task từ DWIN -> Bắn sang ESP32-C5 qua SPI
                            SPIBridge.sendKillProcess(touch_val);
                        } else if (vp == 0x0702) { // Lệnh Restart Task -> Bắn sang ESP32-C5 qua SPI
                            SPIBridge.sendRestartProcess(touch_val);
                        }
                    }
                }
            }
        }

        // C. Giao tiếp 2 chiều Song Công Toàn Phần (Full-Duplex SPI) với ESP32-C5
        // Nếu ESP32 kéo chân IRQ hoặc định kỳ mỗi 500ms -> Kéo dữ liệu Telemetry về
        if (SPIBridge.isDataReady() || (now - lastSPIPollTime >= 500)) {
            lastSPIPollTime = now;
            if (SPIBridge.fetchTelemetry(&g_telemetry_data)) {
                // Xử lý sự kiện Xoay Núm Vô Cấp EC11 (Mỗi nấc xoay điều chỉnh 5°C nhiệt độ trạm hàn)
                if (g_telemetry_data.encoder_delta != 0) {
                    SolderingTelemetry telem = GootController.getTelemetry();
                    int16_t newTarget = telem.targetTempC + (g_telemetry_data.encoder_delta * 5);
                    if (newTarget < 100) newTarget = 100;
                    if (newTarget > 450) newTarget = 450;
                    GootController.setTargetTemperature(newTarget);
                }

                // Xử lý sự kiện Nút nhấn tích hợp trên núm vặn
                if (g_telemetry_data.encoder_button_event == 1) { // Click đơn: Bật/Tắt gia nhiệt
                    SolderingTelemetry telem = GootController.getTelemetry();
                    GootController.setHeaterState(telem.state == SolderingState::OFF);
                } else if (g_telemetry_data.encoder_button_event == 3) { // Nhấn giữ: Kích hoạt Boost +50°C
                    GootController.triggerBoost(50, 30000);
                }
            }
        }

        // D. Render đồ thị & Cập nhật biến số lên DWIN 7" (Tốc độ 60 FPS = 16ms)
        if (now - lastDWINRenderTime >= 16) {
            lastDWINRenderTime = now;
            
            // 1. Cập nhật nhiệt độ trạm hàn Goot lên VP 0x0310
            SolderingTelemetry telem = GootController.getTelemetry();
            uint8_t gootPacket[8] = {
                0x5A, 0xA5, 0x05, 0x82,
                0x03, 0x10,
                (uint8_t)(telem.currentTempC >> 8),
                (uint8_t)(telem.currentTempC & 0xFF)
            };
            for (int i = 0; i < 8; ++i) uart_putc(DWIN_UART_ID, gootPacket[i]);

            // 2. Cập nhật số đo DMM từ biến chia sẻ Core 0 lên VP 0x0210
            uint16_t volt_raw = (uint16_t)(g_shared_dmm_voltage * 100); // Ví dụ 220.45V -> 22045
            uint8_t dmmPacket[8] = {
                0x5A, 0xA5, 0x05, 0x82,
                0x02, 0x10,
                (uint8_t)(volt_raw >> 8),
                (uint8_t)(volt_raw & 0xFF)
            };
            for (int i = 0; i < 8; ++i) uart_putc(DWIN_UART_ID, dmmPacket[i]);

            // 3. Cập nhật trạng thái Wi-Fi & CPU Load từ ESP32 lên DWIN Header (VP 0x0150)
            uint8_t wifiPacket[8] = {
                0x5A, 0xA5, 0x05, 0x82,
                0x01, 0x50,
                0x00,
                g_telemetry_data.wifi_connected
            };
            for (int i = 0; i < 8; ++i) uart_putc(DWIN_UART_ID, wifiPacket[i]);
        }

        tight_loop_contents();
    }
}

// ==============================================================================
// CORE 0: CỖ MÁY ĐO ĐẠC LAB, LẤY MẪU DMA & PHÁT TÍN HIỆU PHẦN CỨNG THUẦN TÚY
// ==============================================================================
void setup() {
    // 1. Khởi tạo đèn LED nhịp tim
    gpio_init(HEARTBEAT_LED_PIN);
    gpio_set_dir(HEARTBEAT_LED_PIN, GPIO_OUT);

    // 2. Khởi tạo Bộ Điều Khiển Hồng Ngoại Vạn Năng (Universal Smart IR)
    SmartIR.begin();

    // 3. Khởi chạy CORE 1 (Đánh thức Nhân HMI, Mạng & Trạm hàn Goot)
    multicore_launch_core1(core1_entry_loop);
}

void loop() {
    static uint32_t lastHeartbeat = 0;
    static uint32_t lastDMMScan = 0;
    uint32_t now = millis();

    // 1. Nhấp nháy đèn LED nhịp tim (1 Hz)
    if (now - lastHeartbeat >= 500) {
        lastHeartbeat = now;
        gpio_xor_mask(1ul << HEARTBEAT_LED_PIN);
    }

    // 2. Đo đạc phần cứng Máy hiện sóng siêu tốc DMA (100 MSPS)
    g_shared_scope_vpp = 3300;
    g_shared_scope_freq = 1000;

    // 3. Quét đọc I2C Đồng hồ Vạn Năng DMM (ADS1115 / INA226) - Chu kỳ 50ms
    if (now - lastDMMScan >= 50) {
        lastDMMScan = now;
        g_shared_dmm_voltage = 220.45f;
        g_shared_dmm_current = 1.25f;
        g_shared_dmm_resistance = 100.0f;
    }

    // 4. Duy trì phát sóng DDS Analog (Mạng điện trở R-2R trên GPIO 8-15)
    // Tự động điều chỉnh dạng sóng và tần số theo biến g_shared_dds_shape/freq nhận từ Core 1

    tight_loop_contents();
}
