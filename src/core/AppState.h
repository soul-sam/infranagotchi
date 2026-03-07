#pragma once

#include <Arduino.h>
#include "domain/TamagotchiState.h"
#include "domain/Metrics.h"
#include "domain/Incident.h"
#include "storage/IncidentBuffer.h"

struct ServiceStatus {
    String name;
    ServiceLevel level;
    unsigned long lastUpdate;
};

class AppState {
public:
    static AppState& instance();

    // Connection state
    bool wifiConnected   = false;
    bool mqttConnected   = false;
    unsigned long lastHeartbeat = 0;

    // Tamagotchi
    TamagotchiMood mood = TamagotchiMood::HEALTHY;

    // Services (up to 8 tracked)
    static constexpr size_t MAX_SERVICES = 8;
    ServiceStatus services[MAX_SERVICES];
    size_t serviceCount = 0;

    // Metrics
    InfraMetrics latestMetrics;
    bool hasMetrics = false;

    // Incidents
    IncidentBuffer incidents;

    // UI
    bool muted = false;
    unsigned long uptime = 0;
    String currentScreen = "main";
    String lastEventTitle = "";
    String lastEventTime  = "";

    // Methods
    void updateServiceStatus(const String& name, ServiceLevel level);
    ServiceLevel getServiceLevel(const String& name);
    TamagotchiMood computeMood();
    void reset();

private:
    AppState() = default;
};
