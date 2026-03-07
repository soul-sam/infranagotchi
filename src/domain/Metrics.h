#pragma once

#include <Arduino.h>

struct InfraMetrics {
    float cpu;
    float ram;
    float disk;
    String net;
    String timestamp;
    unsigned long receivedAt;
};
