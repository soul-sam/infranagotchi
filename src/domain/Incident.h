#pragma once

#include <Arduino.h>
#include "TamagotchiState.h"

struct Incident {
    String type;          // "incident" or "recovery"
    ServiceLevel level;
    String service;
    String title;
    String message;
    String timestamp;
    bool persistent;
    unsigned long receivedAt;  // millis() when received
};
