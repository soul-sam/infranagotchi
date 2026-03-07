#pragma once

#include <Arduino.h>
#include <M5Cardputer.h>

class KeyboardManager {
public:
    void begin();
    void loop();

private:
    void handleKey(char key);
    unsigned long _lastRead = 0;
};
