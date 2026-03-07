#include "core/AppState.h"
#include "core/EventBus.h"

AppState& AppState::instance() {
    static AppState state;
    return state;
}

void AppState::updateServiceStatus(const String& name, ServiceLevel level) {
    for (size_t i = 0; i < serviceCount; i++) {
        if (services[i].name == name) {
            services[i].level = level;
            services[i].lastUpdate = millis();
            return;
        }
    }
    if (serviceCount < MAX_SERVICES) {
        services[serviceCount].name = name;
        services[serviceCount].level = level;
        services[serviceCount].lastUpdate = millis();
        serviceCount++;
    }
}

ServiceLevel AppState::getServiceLevel(const String& name) {
    for (size_t i = 0; i < serviceCount; i++) {
        if (services[i].name == name) {
            return services[i].level;
        }
    }
    return ServiceLevel::UNKNOWN;
}

TamagotchiMood AppState::computeMood() {
    if (!wifiConnected || !mqttConnected) {
        mood = TamagotchiMood::OFFLINE;
        return mood;
    }

    bool hasCritical = false;
    bool hasWarning  = false;
    bool hasRecovery = false;

    for (size_t i = 0; i < serviceCount; i++) {
        switch (services[i].level) {
            case ServiceLevel::CRITICAL: hasCritical = true; break;
            case ServiceLevel::WARNING:  hasWarning = true;  break;
            case ServiceLevel::RECOVERING: hasRecovery = true; break;
            default: break;
        }
    }

    // Active incidents take priority over heartbeat timeout
    if (hasCritical) {
        mood = TamagotchiMood::CRITICAL;
    } else if (hasRecovery) {
        mood = TamagotchiMood::RECOVERING;
    } else if (hasWarning) {
        mood = TamagotchiMood::WARNING;
    } else if (millis() - lastHeartbeat > 90000 && lastHeartbeat > 0) {
        // Only go OFFLINE for heartbeat timeout when no active incidents
        mood = TamagotchiMood::OFFLINE;
    } else {
        mood = TamagotchiMood::HEALTHY;
    }

    return mood;
}

void AppState::reset() {
    wifiConnected = false;
    mqttConnected = false;
    lastHeartbeat = 0;
    mood = TamagotchiMood::HEALTHY;
    serviceCount = 0;
    hasMetrics = false;
    muted = false;
    uptime = 0;
    currentScreen = "main";
    lastEventTitle = "";
    lastEventTime = "";
}
