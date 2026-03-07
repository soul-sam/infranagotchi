#include "EventBus.h"

EventBus& EventBus::instance() {
    static EventBus bus;
    return bus;
}

uint32_t EventBus::subscribe(EventType type, EventCallback callback) {
    uint32_t id = _nextId++;
    _subscriptions.push_back({type, callback, id});
    return id;
}

void EventBus::unsubscribe(uint32_t subscriptionId) {
    _subscriptions.erase(
        std::remove_if(_subscriptions.begin(), _subscriptions.end(),
            [subscriptionId](const EventSubscription& s) {
                return s.id == subscriptionId;
            }),
        _subscriptions.end()
    );
}

void EventBus::publish(EventType type, void* data) {
    for (auto& sub : _subscriptions) {
        if (sub.type == type) {
            sub.callback(data);
        }
    }
}
