#pragma once

#include <Arduino.h>
#include "domain/Incident.h"
#include "core/Config.h"

class IncidentBuffer {
public:
    void push(const Incident& incident);
    const Incident& get(size_t index) const;
    size_t count() const;
    void clear();
    bool isEmpty() const;
    const Incident& latest() const;

private:
    Incident _buffer[Config::MAX_INCIDENTS];
    size_t _head = 0;
    size_t _count = 0;
};
