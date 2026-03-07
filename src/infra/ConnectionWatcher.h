#pragma once

#include <Arduino.h>

class ConnectionWatcher {
public:
    void begin();
    void loop();

private:
    unsigned long _lastCheck = 0;
    bool _heartbeatTimedOut = false;
};
