#include "infra/WifiManager.h"
#include "core/Config.h"
#include "core/EventBus.h"
#include "core/AppState.h"

void WifiManager::begin() {
    WiFi.mode(WIFI_STA);
    WiFi.setAutoReconnect(true);
    connect();
}

void WifiManager::loop() {
    bool connected = WiFi.status() == WL_CONNECTED;

    if (connected && !_wasConnected) {
        Serial.printf("[WiFi] Connected: %s\n", WiFi.localIP().toString().c_str());
        AppState::instance().wifiConnected = true;
        EventBus::instance().publish(EventType::WIFI_CONNECTED);
        _wasConnected = true;
    }

    if (!connected && _wasConnected) {
        Serial.println("[WiFi] Disconnected");
        AppState::instance().wifiConnected = false;
        EventBus::instance().publish(EventType::WIFI_DISCONNECTED);
        _wasConnected = false;
    }

    if (!connected && millis() - _lastAttempt > Config::WIFI_RECONNECT_MS) {
        connect();
    }
}

bool WifiManager::isConnected() const {
    return WiFi.status() == WL_CONNECTED;
}

int WifiManager::getRSSI() const {
    return WiFi.RSSI();
}

String WifiManager::getIP() const {
    return WiFi.localIP().toString();
}

void WifiManager::connect() {
    _lastAttempt = millis();
    Serial.printf("[WiFi] Connecting to %s...\n", Config::WIFI_SSID);
    WiFi.begin(Config::WIFI_SSID, Config::WIFI_PASSWORD);
}
