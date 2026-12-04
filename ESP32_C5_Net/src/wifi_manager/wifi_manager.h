#pragma once

#include <Arduino.h>
#include <WiFi.h>
#include <vector>
#include <Preferences.h>
#include "makerstation_protocol.h"

struct WiFiCredential {
    String ssid;
    String password;
};

// Không bao giờ bật SoftAP. Mất mạng: quét ngầm mỗi 10 s, gặp mạng đã lưu thì tự nối lại.
// Mọi thao tác quét/kết nối đều bất đồng bộ để loop() (SPI, cảm biến) không bị chặn.
class MakerWiFiManager {
public:
    void begin();
    void loop();

    void triggerScan();                                          // Quét theo yêu cầu từ màn hình
    void connectNewNetwork(const String& ssid, const String& pass); // Lưu vào NVS khi kết nối thành công
    void forgetNetwork(const String& ssid);

    MsWifiState getState() const { return m_state; }
    String getCurrentSSID() const { return m_currentSSID; }
    String getCurrentIP() const { return m_currentIP; }
    int8_t getRSSI() const { return m_currentRSSI; }
    const std::vector<String>& getScannedNetworks() const { return m_scannedSSIDs; }

private:
    void loadCredentialsFromNVS();
    void saveCredentialsToNVS();
    void rememberNetwork(const String& ssid, const String& pass);
    void handleScanResult(int n);

    static constexpr uint32_t BACKGROUND_SCAN_MS = 10000;
    static constexpr uint32_t CONNECT_TIMEOUT_MS = 15000;
    static constexpr size_t   MAX_SAVED = 10;

    MsWifiState m_state = MS_WIFI_DISCONNECTED;
    String m_currentSSID;
    String m_currentIP = "0.0.0.0";
    int8_t m_currentRSSI = 0;

    std::vector<WiFiCredential> m_savedNetworks;  // Phần tử đầu = ưu tiên cao nhất
    std::vector<String> m_scannedSSIDs;
    WiFiCredential m_pending;                     // Mạng mới đang thử, chỉ lưu khi nối được
    bool m_scanIsBackground = false;
    bool m_scanRunning = false;

    Preferences m_prefs;
    uint32_t m_lastScanTime = 0;
    uint32_t m_connectStart = 0;
};

extern MakerWiFiManager WiFiMgr;
