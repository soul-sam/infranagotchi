#pragma once

#include <Arduino.h>

enum class TamagotchiMood {
    HEALTHY,
    WARNING,
    CRITICAL,
    RECOVERING,
    OFFLINE,
};

enum class ServiceLevel {
    OK,
    WARNING,
    CRITICAL,
    RECOVERING,
    UNKNOWN,
};

const char* moodToFace(TamagotchiMood mood);
const char* moodToLabel(TamagotchiMood mood);
uint16_t moodToColor(TamagotchiMood mood);
const char* serviceLevelToLabel(ServiceLevel level);
uint16_t serviceLevelToColor(ServiceLevel level);
ServiceLevel stringToServiceLevel(const String& str);
