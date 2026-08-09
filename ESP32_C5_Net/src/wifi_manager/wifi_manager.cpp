#include "wifi_manager.h"

MakerWiFiManager WiFiMgr;

MakerWiFiManager::MakerWiFiManager()
    : m_state(WiFiState::DISCONNECTED)
    , m_currentSSID("")
    , m_currentIP("0.0.0.0")
    , m_currentRSSI(0)
    , m_lastScanTime(0)
    , m_lastStatusBroadcastTime(0) {
}

void MakerWiFiManager::begin() {
    WiFi.mode(WIFI_STA); // Chỉ chạy chế độ Client (STA), tuyệt đối không tự phát SoftAP gây rối
    WiFi.disconnect();

    loadCredentialsFromNVS();

    // Thử kết nối ngay nếu có mạng lưu sẵn
    if (!m_savedNetworks.empty()) {
        attemptAutoReconnect();
    } else {
        m_state = WiFiState::DISCONNECTED;
        notifyRP2350StatusChange();
    }
}

void MakerWiFiManager::loop() {
    uint32_t now = millis();

    // 1. Nếu đang kết nối Wi-Fi
    if (WiFi.status() == WL_CONNECTED) {
        if (m_state != WiFiState::CONNECTED) {
            m_state = WiFiState::CONNECTED;
            m_currentSSID = WiFi.SSID();
            m_currentIP = WiFi.localIP().toString();
            m_currentRSSI = WiFi.RSSI();
            notifyRP2350StatusChange();
        }

        // Định kỳ cập nhật RSSI
        if (now - m_lastStatusBroadcastTime >= 5000) {
            m_lastStatusBroadcastTime = now;
            m_currentRSSI = WiFi.RSSI();
            notifyRP2350StatusChange();
        }
        return;
    }

    // 2. Nếu bị MẤT KẾT NỐI (DISCONNECTED)
    if (m_state == WiFiState::CONNECTED) {
        // Vừa mới rớt mạng
        m_state = WiFiState::DISCONNECTED;
        m_currentSSID = "";
        m_currentIP = "0.0.0.0";
        m_currentRSSI = 0;
        notifyRP2350StatusChange(); // Gửi lệnh để DWIN hiện Banner cảnh báo màu vàng
    }

    // 3. Cơ chế Quét Ngầm Định Kỳ (Mỗi 10 giây 1 lần) tìm mạng quen thuộc
    if (m_state == WiFiState::DISCONNECTED) {
        if (now - m_lastScanTime >= BACKGROUND_SCAN_INTERVAL) {
            m_lastScanTime = now;
            attemptAutoReconnect();
        }
    }
}

bool MakerWiFiManager::attemptAutoReconnect() {
    if (m_savedNetworks.empty()) {
        return false; // Không có mạng lưu trong NVS, giữ nguyên Offline
    }

    int n = WiFi.scanNetworks(false, false); // Quét nhanh
    if (n <= 0) return false;

    // So khớp danh sách quét được với danh sách trong NVS theo thứ tự ưu tiên
    for (const auto& saved : m_savedNetworks) {
        for (int i = 0; i < n; ++i) {
            if (WiFi.SSID(i) == saved.ssid) {
                // TÌM THẤY MẠNG QUEN THUỘC -> TỰ ĐỘNG KẾT NỐI LẠI NGAY
                m_state = WiFiState::CONNECTING;
                notifyRP2350StatusChange();
                
                WiFi.begin(saved.ssid.c_str(), saved.password.c_str());
                return true;
            }
        }
    }

    // Nếu không thấy mạng quen thuộc nào -> Giữ nguyên trạng thái Offline, KHÔNG BẬT AP
    m_state = WiFiState::DISCONNECTED;
    return false;
}

void MakerWiFiManager::triggerScan() {
    m_state = WiFiState::SCANNING_MANUAL;
    int n = WiFi.scanNetworks(false, false);
    m_scannedSSIDs.clear();
    for (int i = 0; i < n; ++i) {
        m_scannedSSIDs.push_back(WiFi.SSID(i));
    }
    m_state = (WiFi.status() == WL_CONNECTED) ? WiFiState::CONNECTED : WiFiState::DISCONNECTED;
    // Bắn danh sách SSIDs quét được sang RP2350 để hiện lên bảng chọn mạng DWIN
}

bool MakerWiFiManager::connectNewNetwork(const String& ssid, const String& pass) {
    m_state = WiFiState::CONNECTING;
    notifyRP2350StatusChange();

    WiFi.disconnect();
    WiFi.begin(ssid.c_str(), pass.c_str());

    uint32_t startWait = millis();
    while (WiFi.status() != WL_CONNECTED && millis() - startWait < 8000) {
        delay(100);
    }

    if (WiFi.status() == WL_CONNECTED) {
        m_state = WiFiState::CONNECTED;
        m_currentSSID = ssid;
        m_currentIP = WiFi.localIP().toString();
        m_currentRSSI = WiFi.RSSI();

        // Lưu vào danh sách NVS
        WiFiCredential cred = {ssid, pass, 0};
        m_savedNetworks.insert(m_savedNetworks.begin(), cred);
        if (m_savedNetworks.size() > 10) m_savedNetworks.pop_back(); // Giới hạn 10 mạng
        saveCredentialsToNVS();

        notifyRP2350StatusChange(); // Gửi lệnh tắt Banner cảnh báo trên DWIN
        return true;
    } else {
        m_state = WiFiState::DISCONNECTED;
        notifyRP2350StatusChange();
        return false;
    }
}

void MakerWiFiManager::forgetNetwork(const String& ssid) {
    for (auto it = m_savedNetworks.begin(); it != m_savedNetworks.end(); ++it) {
        if (it->ssid == ssid) {
            m_savedNetworks.erase(it);
            saveCredentialsToNVS();
            break;
        }
    }
}

void MakerWiFiManager::loadCredentialsFromNVS() {
    m_savedNetworks.clear();
    m_prefs.begin("wifi_cfg", true);
    int count = m_prefs.getInt("count", 0);
    for (int i = 0; i < count && i < 10; ++i) {
        String key_s = "s_" + String(i);
        String key_p = "p_" + String(i);
        String s = m_prefs.getString(key_s.c_str(), "");
        String p = m_prefs.getString(key_p.c_str(), "");
        if (s.length() > 0) {
            m_savedNetworks.push_back({s, p, i});
        }
    }
    m_prefs.end();
}

void MakerWiFiManager::saveCredentialsToNVS() {
    m_prefs.begin("wifi_cfg", false);
    m_prefs.putInt("count", m_savedNetworks.size());
    for (size_t i = 0; i < m_savedNetworks.size(); ++i) {
        String key_s = "s_" + String(i);
        String key_p = "p_" + String(i);
        m_prefs.putString(key_s.c_str(), m_savedNetworks[i].ssid);
        m_prefs.putString(key_p.c_str(), m_savedNetworks[i].password);
    }
    m_prefs.end();
}

void MakerWiFiManager::notifyRP2350StatusChange() {
    // Đóng gói bản tin UART gửi sang RP2350
    // Format: WIFI_STATUS:<STATE>:<SSID>:<IP>:<RSSI>\n
    String stateStr = (m_state == WiFiState::CONNECTED) ? "CONNECTED" :
                      (m_state == WiFiState::CONNECTING) ? "CONNECTING" : "DISCONNECTED";

    String packet = "WIFI_STATUS:" + stateStr + ":" + m_currentSSID + ":" + m_currentIP + ":" + String(m_currentRSSI) + "\n";
    Serial.print(packet);
}
