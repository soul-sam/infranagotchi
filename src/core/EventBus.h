#pragma once

#include <Arduino.h>
#include <functional>
#include <vector>
#include <map>

enum class EventType {
    INCIDENT_RECEIVED,
    RECOVERY_RECEIVED,
    METRICS_RECEIVED,
    HEARTBEAT_RECEIVED,
    WIFI_CONNECTED,
    WIFI_DISCONNECTED,
    BROKER_CONNECTED,
    BROKER_DISCONNECTED,
    HEARTBEAT_TIMEOUT,
    STATE_CHANGED,
    COMMAND_RECEIVED,
    KEY_PRESSED,
    MUTE_TOGGLED,
    SCREEN_CHANGED,
    VOICE_RECORD_START,
    VOICE_RECORD_STOP,
    VOICE_RESPONSE_RECEIVED,
};

using EventCallback = std::function<void(void* data)>;

struct EventSubscription {
    EventType type;
    EventCallback callback;
    uint32_t id;
};

class EventBus {
public:
    static EventBus& instance();

    uint32_t subscribe(EventType type, EventCallback callback);
    void unsubscribe(uint32_t subscriptionId);
    void publish(EventType type, void* data = nullptr);

private:
    EventBus() = default;
    std::vector<EventSubscription> _subscriptions;
    uint32_t _nextId = 1;
};
