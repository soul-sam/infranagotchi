#include "input/KeyboardManager.h"
#include "core/EventBus.h"
#include "core/AppState.h"

void KeyboardManager::begin() {
    _lastRead = millis();
}

void KeyboardManager::loop() {
    if (millis() - _lastRead < 50) return;
    _lastRead = millis();

    // M5Cardputer.update() is called once in main loop — no duplicate here
    if (M5Cardputer.Keyboard.isChange() && M5Cardputer.Keyboard.isPressed()) {
        Keyboard_Class::KeysState state = M5Cardputer.Keyboard.keysState();

        for (auto key : state.word) {
            handleKey(key);
        }
    }
}

void KeyboardManager::handleKey(char key) {
    // Normalize to uppercase
    char k = toupper(key);

    static char keyData;
    keyData = k;
    EventBus::instance().publish(EventType::KEY_PRESSED, &keyData);

    Serial.printf("[KB] Key pressed: %c\n", k);
}
