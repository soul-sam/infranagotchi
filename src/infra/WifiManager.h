#pragma once

#include <Arduino.h>
#include <WiFi.h>

class WifiManager {
public:
    void begin();
    void loop();
    bool isConnected() const;
    int getRSSI() const;
    String getIP() const;

private:
    void connect();
    unsigned long _lastAttempt = 0;
    bool _wasConnected = false;
};
