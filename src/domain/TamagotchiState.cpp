#include "TamagotchiState.h"
#include <M5Unified.h>

const char* moodToFace(TamagotchiMood mood) {
    switch (mood) {
        case TamagotchiMood::HEALTHY:    return "(^_^)";
        case TamagotchiMood::WARNING:    return "(*_*)";
        case TamagotchiMood::CRITICAL:   return "(x_x)";
        case TamagotchiMood::RECOVERING: return "(^_^)'";
        case TamagotchiMood::OFFLINE:    return "(-_-)";
        default:                         return "(?.?)";
    }
}

const char* moodToLabel(TamagotchiMood mood) {
    switch (mood) {
        case TamagotchiMood::HEALTHY:    return "HEALTHY";
        case TamagotchiMood::WARNING:    return "WARNING";
        case TamagotchiMood::CRITICAL:   return "CRITICAL";
        case TamagotchiMood::RECOVERING: return "RECOVERING";
        case TamagotchiMood::OFFLINE:    return "OFFLINE";
        default:                         return "UNKNOWN";
    }
}

uint16_t moodToColor(TamagotchiMood mood) {
    switch (mood) {
        case TamagotchiMood::HEALTHY:    return TFT_GREEN;
        case TamagotchiMood::WARNING:    return TFT_YELLOW;
        case TamagotchiMood::CRITICAL:   return TFT_RED;
        case TamagotchiMood::RECOVERING: return TFT_CYAN;
        case TamagotchiMood::OFFLINE:    return TFT_DARKGREY;
        default:                         return TFT_WHITE;
    }
}

const char* serviceLevelToLabel(ServiceLevel level) {
    switch (level) {
        case ServiceLevel::OK:         return "OK";
        case ServiceLevel::WARNING:    return "WARN";
        case ServiceLevel::CRITICAL:   return "DOWN";
        case ServiceLevel::RECOVERING: return "RECV";
        case ServiceLevel::UNKNOWN:    return "----";
        default:                       return "????";
    }
}

uint16_t serviceLevelToColor(ServiceLevel level) {
    switch (level) {
        case ServiceLevel::OK:         return TFT_GREEN;
        case ServiceLevel::WARNING:    return TFT_YELLOW;
        case ServiceLevel::CRITICAL:   return TFT_RED;
        case ServiceLevel::RECOVERING: return TFT_CYAN;
        case ServiceLevel::UNKNOWN:    return TFT_DARKGREY;
        default:                       return TFT_WHITE;
    }
}

ServiceLevel stringToServiceLevel(const String& str) {
    if (str == "ok" || str == "healthy")       return ServiceLevel::OK;
    if (str == "warning" || str == "warn")     return ServiceLevel::WARNING;
    if (str == "critical" || str == "error")   return ServiceLevel::CRITICAL;
    if (str == "recovering" || str == "recovery") return ServiceLevel::RECOVERING;
    return ServiceLevel::UNKNOWN;
}
