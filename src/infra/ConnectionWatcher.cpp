#include "infra/ConnectionWatcher.h"
#include "core/Config.h"
#include "core/EventBus.h"
#include "core/AppState.h"

void ConnectionWatcher::begin() {
    _lastCheck = millis();
    _heartbeatTimedOut = false;
}

void ConnectionWatcher::loop() {
    if (millis() - _lastCheck < 5000) return;
    _lastCheck = millis();

    AppState& state = AppState::instance();

    // Check heartbeat timeout
    if (state.lastHeartbeat > 0 &&
        millis() - state.lastHeartbeat > Config::HEARTBEAT_TIMEOUT_MS) {
        if (!_heartbeatTimedOut) {
            _heartbeatTimedOut = true;
            Serial.println("[Watchdog] Heartbeat timeout!");
            EventBus::instance().publish(EventType::HEARTBEAT_TIMEOUT);
            state.computeMood();
        }
    } else {
        _heartbeatTimedOut = false;
    }

    // Update uptime
    state.uptime = millis() / 1000;

    // Recompute mood periodically
    state.computeMood();
}
