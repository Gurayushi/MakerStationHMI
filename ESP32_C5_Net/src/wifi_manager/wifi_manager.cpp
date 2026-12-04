#include "wifi_manager.h"

MakerWiFiManager WiFiMgr;

void MakerWiFiManager::begin() {
    WiFi.mode(WIFI_STA);
    WiFi.disconnect();
    loadCredentialsFromNVS();
    m_lastScanTime = millis() - BACKGROUND_SCAN_MS;  // Quét ngay ở vòng loop đầu tiên
}

void MakerWiFiManager::loop() {
    uint32_t now = millis();

    if (m_scanRunning) {
        int n = WiFi.scanComplete();
        if (n != WIFI_SCAN_RUNNING) {
            m_scanRunning = false;
            handleScanResult(n);
        }
    }

    if (WiFi.status() == WL_CONNECTED) {
        if (m_state != MS_WIFI_CONNECTED) {
            m_state = MS_WIFI_CONNECTED;
            m_currentSSID = WiFi.SSID();
            m_currentIP = WiFi.localIP().toString();
            if (m_pending.ssid.length() && m_pending.ssid == m_currentSSID) {
                rememberNetwork(m_pending.ssid, m_pending.password);
                m_pending = {};
            }
        }
        m_currentRSSI = WiFi.RSSI();
        return;
    }

    if (m_state == MS_WIFI_CONNECTED) {
        m_state = MS_WIFI_DISCONNECTED;
        m_currentSSID = "";
        m_currentIP = "0.0.0.0";
        m_currentRSSI = 0;
    }

    if (m_state == MS_WIFI_CONNECTING && now - m_connectStart > CONNECT_TIMEOUT_MS) {
        m_state = MS_WIFI_DISCONNECTED;
        m_pending = {};  // Sai mật khẩu / ngoài vùng phủ: không lưu
    }

    if (m_state == MS_WIFI_DISCONNECTED && !m_scanRunning && !m_savedNetworks.empty() &&
        now - m_lastScanTime >= BACKGROUND_SCAN_MS) {
        m_lastScanTime = now;
        m_scanIsBackground = true;
        m_scanRunning = (WiFi.scanNetworks(true) == WIFI_SCAN_RUNNING);
    }
}

void MakerWiFiManager::handleScanResult(int n) {
    m_scannedSSIDs.clear();
    for (int i = 0; i < n; ++i) m_scannedSSIDs.push_back(WiFi.SSID(i));
    WiFi.scanDelete();

    if (!m_scanIsBackground || m_state != MS_WIFI_DISCONNECTED) return;
    for (const auto& saved : m_savedNetworks) {
        for (const auto& seen : m_scannedSSIDs) {
            if (seen == saved.ssid) {
                WiFi.begin(saved.ssid.c_str(), saved.password.c_str());
                m_state = MS_WIFI_CONNECTING;
                m_connectStart = millis();
                return;
            }
        }
    }
}

void MakerWiFiManager::triggerScan() {
    if (m_scanRunning) return;
    m_scanIsBackground = false;
    m_scanRunning = (WiFi.scanNetworks(true) == WIFI_SCAN_RUNNING);
}

void MakerWiFiManager::connectNewNetwork(const String& ssid, const String& pass) {
    m_pending = {ssid, pass};
    WiFi.disconnect();
    WiFi.begin(ssid.c_str(), pass.c_str());
    m_state = MS_WIFI_CONNECTING;
    m_connectStart = millis();
}

void MakerWiFiManager::rememberNetwork(const String& ssid, const String& pass) {
    for (auto it = m_savedNetworks.begin(); it != m_savedNetworks.end(); ++it) {
        if (it->ssid == ssid) { m_savedNetworks.erase(it); break; }  // Không lưu trùng
    }
    m_savedNetworks.insert(m_savedNetworks.begin(), {ssid, pass});
    if (m_savedNetworks.size() > MAX_SAVED) m_savedNetworks.pop_back();
    saveCredentialsToNVS();
}

void MakerWiFiManager::forgetNetwork(const String& ssid) {
    for (auto it = m_savedNetworks.begin(); it != m_savedNetworks.end(); ++it) {
        if (it->ssid == ssid) {
            m_savedNetworks.erase(it);
            saveCredentialsToNVS();
            return;
        }
    }
}

void MakerWiFiManager::loadCredentialsFromNVS() {
    m_savedNetworks.clear();
    m_prefs.begin("wifi_cfg", true);
    int count = m_prefs.getInt("count", 0);
    for (int i = 0; i < count && i < (int)MAX_SAVED; ++i) {
        String s = m_prefs.getString(("s_" + String(i)).c_str(), "");
        String p = m_prefs.getString(("p_" + String(i)).c_str(), "");
        if (s.length() > 0) m_savedNetworks.push_back({s, p});
    }
    m_prefs.end();
}

void MakerWiFiManager::saveCredentialsToNVS() {
    m_prefs.begin("wifi_cfg", false);
    m_prefs.putInt("count", m_savedNetworks.size());
    for (size_t i = 0; i < m_savedNetworks.size(); ++i) {
        m_prefs.putString(("s_" + String(i)).c_str(), m_savedNetworks[i].ssid);
        m_prefs.putString(("p_" + String(i)).c_str(), m_savedNetworks[i].password);
    }
    m_prefs.end();
}
