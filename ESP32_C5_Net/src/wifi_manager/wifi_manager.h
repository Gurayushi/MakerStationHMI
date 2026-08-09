#pragma once

#include <Arduino.h>
#include <WiFi.h>
#include <vector>
#include <Preferences.h>

struct WiFiCredential {
    String ssid;
    String password;
    int priority; // Mức độ ưu tiên kết nối (0 = cao nhất)
};

enum class WiFiState {
    CONNECTED,          // Đã kết nối Wi-Fi thành công
    DISCONNECTED,       // Mất kết nối, đang quét ngầm tìm mạng quen thuộc
    CONNECTING,         // Đang thực hiện bắt tay kết nối
    SCANNING_MANUAL     // Đang quét mạng theo yêu cầu của người dùng từ DWIN HMI
};

class MakerWiFiManager {
public:
    MakerWiFiManager();
    void begin();
    void loop();

    // Các hàm tương tác với DWIN HMI
    void triggerScan();                             // Người dùng bấm quét mạng trên màn hình DWIN
    bool connectNewNetwork(const String& ssid, const String& pass); // Kết nối mạng mới từ bàn phím DWIN
    void forgetNetwork(const String& ssid);        // Xóa mạng khỏi bộ nhớ NVS
    
    // Getter trạng thái
    WiFiState getState() const { return m_state; }
    String getCurrentSSID() const { return m_currentSSID; }
    String getCurrentIP() const { return m_currentIP; }
    int8_t getRSSI() const { return m_currentRSSI; }
    
    // Danh sách mạng quét được gần nhất
    const std::vector<String>& getScannedNetworks() const { return m_scannedSSIDs; }

private:
    void loadCredentialsFromNVS();
    void saveCredentialsToNVS();
    bool attemptAutoReconnect();                    // Quét ngầm và tự kết nối lại mạng trong NVS
    void notifyRP2350StatusChange();                // Gửi thông báo trạng thái sang RP2350 qua UART

    WiFiState m_state;
    String m_currentSSID;
    String m_currentIP;
    int8_t m_currentRSSI;

    std::vector<WiFiCredential> m_savedNetworks;   // Tối đa 10 profile mạng lưu trong Flash NVS
    std::vector<String> m_scannedSSIDs;

    Preferences m_prefs;
    uint32_t m_lastScanTime;
    uint32_t m_lastStatusBroadcastTime;
    const uint32_t BACKGROUND_SCAN_INTERVAL = 10000; // 10 giây quét ngầm 1 lần khi mất Wi-Fi
};

extern MakerWiFiManager WiFiMgr;
