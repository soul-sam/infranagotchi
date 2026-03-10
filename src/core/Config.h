#pragma once

#include <Arduino.h>

namespace Config {

// ─── WiFi ───────────────────────────────────────────────
constexpr const char* WIFI_SSID     = "Samuel";
constexpr const char* WIFI_PASSWORD = "Cthulhu2209";

// ─── MQTT ───────────────────────────────────────────────
constexpr const char* MQTT_BROKER   = "195.35.19.121";
constexpr uint16_t    MQTT_PORT     = 1883;
constexpr const char* MQTT_USER     = "cardputer";
constexpr const char* MQTT_PASS     = "53ZVTUZoN0Pcc9LEy9k5gJnVGaGbethJ";
constexpr const char* MQTT_CLIENT   = "cardputer-01";

// ─── MQTT Topics ────────────────────────────────────────
constexpr const char* TOPIC_EVENTS    = "infra/events";
constexpr const char* TOPIC_METRICS   = "infra/metrics";
constexpr const char* TOPIC_HEARTBEAT = "infra/heartbeat";
constexpr const char* TOPIC_COMMANDS  = "infra/device/cardputer/commands";
constexpr const char* TOPIC_STATUS    = "infra/device/cardputer/status";

// ─── Timing (ms) ───────────────────────────────────────
constexpr unsigned long HEARTBEAT_TIMEOUT_MS    = 90000;   // 90s no heartbeat → offline
constexpr unsigned long STATUS_PUBLISH_MS       = 30000;   // publish device status every 30s
constexpr unsigned long WIFI_RECONNECT_MS       = 5000;
constexpr unsigned long MQTT_RECONNECT_MS       = 5000;
constexpr unsigned long ANIMATION_FRAME_MS      = 80;
constexpr unsigned long METRICS_REFRESH_MS      = 10000;
constexpr unsigned long SCREEN_REFRESH_MS       = 100;

// ─── Incident Buffer ───────────────────────────────────
constexpr size_t MAX_INCIDENTS = 20;

// ─── Display ────────────────────────────────────────────
constexpr int SCREEN_WIDTH  = 240;
constexpr int SCREEN_HEIGHT = 135;

// ─── Device ─────────────────────────────────────────────
constexpr const char* DEVICE_NAME = "cardputer-01";

// ─── Voice AI Backend ──────────────────────────────────
constexpr const char* VOICE_AI_HOST = "195.35.19.121";
constexpr uint16_t    VOICE_AI_PORT = 8088;

}  // namespace Config
