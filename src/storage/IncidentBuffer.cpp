#include "storage/IncidentBuffer.h"

void IncidentBuffer::push(const Incident& incident) {
    _buffer[_head] = incident;
    _head = (_head + 1) % Config::MAX_INCIDENTS;
    if (_count < Config::MAX_INCIDENTS) {
        _count++;
    }
}

const Incident& IncidentBuffer::get(size_t index) const {
    // index 0 = most recent
    size_t actualIndex;
    if (_count < Config::MAX_INCIDENTS) {
        actualIndex = (_count - 1) - index;
    } else {
        actualIndex = (_head + Config::MAX_INCIDENTS - 1 - index) % Config::MAX_INCIDENTS;
    }
    return _buffer[actualIndex];
}

size_t IncidentBuffer::count() const {
    return _count;
}

void IncidentBuffer::clear() {
    _head = 0;
    _count = 0;
}

bool IncidentBuffer::isEmpty() const {
    return _count == 0;
}

const Incident& IncidentBuffer::latest() const {
    return get(0);
}
