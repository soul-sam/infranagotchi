#include "infra/MqttManager.h"
#include "core/Config.h"
#include "core/EventBus.h"
#include "core/AppState.h"
#include "domain/Incident.h"
#include "domain/Metrics.h"
#include <ArduinoJson.h>

void MqttManager::begin() {
    _mqttClient.setClient(_wifiClient);
    _mqttClient.setServer(Config::MQTT_BROKER, Config::MQTT_PORT);
    _mqttClient.setBufferSize(1024);
    _mqttClient.setCallback([this](char* topic, byte* payload, unsigned int length) {
        this->onMessage(topic, payload, length);
    });
}

void MqttManager::loop() {
    if (!AppState::instance().wifiConnected) return;

    if (!_mqttClient.connected()) {
        if (_wasConnected) {
            Serial.println("[MQTT] Disconnected");
            AppState::instance().mqttConnected = false;
            EventBus::instance().publish(EventType::BROKER_DISCONNECTED);
            _wasConnected = false;
        }
        if (millis() - _lastAttempt > Config::MQTT_RECONNECT_MS) {
            reconnect();
        }
    } else {
        if (!_wasConnected) {
            Serial.println("[MQTT] Connected");
            AppState::instance().mqttConnected = true;
            EventBus::instance().publish(EventType::BROKER_CONNECTED);
            _wasConnected = true;
        }
        _mqttClient.loop();
    }
}

bool MqttManager::isConnected() {
    return _mqttClient.connected();
}

void MqttManager::publish(const char* topic, const char* payload) {
    if (_mqttClient.connected()) {
        _mqttClient.publish(topic, payload);
    }
}

void MqttManager::reconnect() {
    _lastAttempt = millis();
    Serial.printf("[MQTT] Connecting to %s:%d...\n", Config::MQTT_BROKER, Config::MQTT_PORT);

    String clientId = String(Config::MQTT_CLIENT) + "-" + String(random(0xffff), HEX);

    bool connected;
    if (strlen(Config::MQTT_USER) > 0) {
        connected = _mqttClient.connect(clientId.c_str(), Config::MQTT_USER, Config::MQTT_PASS);
    } else {
        connected = _mqttClient.connect(clientId.c_str());
    }

    if (connected) {
        subscribe();
    } else {
        Serial.printf("[MQTT] Failed, rc=%d\n", _mqttClient.state());
    }
}

void MqttManager::subscribe() {
    _mqttClient.subscribe(Config::TOPIC_EVENTS);
    _mqttClient.subscribe(Config::TOPIC_METRICS);
    _mqttClient.subscribe(Config::TOPIC_HEARTBEAT);
    _mqttClient.subscribe(Config::TOPIC_COMMANDS);
    Serial.println("[MQTT] Subscribed to all topics");
}

void MqttManager::onMessage(char* topic, byte* payload, unsigned int length) {
    char buffer[1024];
    size_t copyLen = min((unsigned int)1023, length);
    memcpy(buffer, payload, copyLen);
    buffer[copyLen] = '\0';

    Serial.printf("[MQTT] %s: %s\n", topic, buffer);
    processPayload(topic, buffer);
}

void MqttManager::processPayload(const char* topic, const char* payload) {
    JsonDocument doc;
    DeserializationError err = deserializeJson(doc, payload);
    if (err) {
        Serial.printf("[MQTT] JSON parse error: %s\n", err.c_str());
        return;
    }

    const char* type = doc["type"] | "unknown";
    AppState& state = AppState::instance();

    // Any valid MQTT message proves the pipeline is alive
    state.lastHeartbeat = millis();

    // ─── Heartbeat ──────────────────────────────────────
    if (strcmp(type, "heartbeat") == 0) {
        state.lastHeartbeat = millis();
        EventBus::instance().publish(EventType::HEARTBEAT_RECEIVED);
        return;
    }

    // ─── Metrics ────────────────────────────────────────
    if (strcmp(type, "metrics") == 0) {
        state.latestMetrics.cpu  = doc["cpu"] | 0.0f;
        state.latestMetrics.ram  = doc["ram"] | 0.0f;
        state.latestMetrics.disk = doc["disk"] | 0.0f;
        state.latestMetrics.net  = doc["net"] | "0";
        state.latestMetrics.timestamp  = doc["timestamp"] | "";
        state.latestMetrics.receivedAt = millis();
        state.hasMetrics = true;
        EventBus::instance().publish(EventType::METRICS_RECEIVED);
        return;
    }

    // ─── Recovery ───────────────────────────────────────
    if (strcmp(type, "recovery") == 0) {
        String service = doc["service"] | "unknown";
        state.updateServiceStatus(service, ServiceLevel::OK);

        Incident inc;
        inc.type       = "recovery";
        inc.level      = ServiceLevel::OK;
        inc.service    = service;
        inc.title      = doc["title"] | "Service recovered";
        inc.message    = doc["message"] | "";
        inc.timestamp  = doc["timestamp"] | "";
        inc.persistent = false;
        inc.receivedAt = millis();
        state.incidents.push(inc);

        state.lastEventTitle = inc.title;
        // Extract time from timestamp (HH:MM)
        if (inc.timestamp.length() >= 16) {
            state.lastEventTime = inc.timestamp.substring(11, 16);
        }

        state.computeMood();
        EventBus::instance().publish(EventType::RECOVERY_RECEIVED, nullptr);
        return;
    }

    // ─── Incident ───────────────────────────────────────
    if (strcmp(type, "incident") == 0) {
        String service = doc["service"] | "unknown";
        String levelStr = doc["level"] | "warning";
        ServiceLevel level = stringToServiceLevel(levelStr);

        state.updateServiceStatus(service, level);

        Incident inc;
        inc.type       = "incident";
        inc.level      = level;
        inc.service    = service;
        inc.title      = doc["title"] | "Incident";
        inc.message    = doc["message"] | "";
        inc.timestamp  = doc["timestamp"] | "";
        inc.persistent = doc["persistent"] | false;
        inc.receivedAt = millis();
        state.incidents.push(inc);

        state.lastEventTitle = inc.title;
        if (inc.timestamp.length() >= 16) {
            state.lastEventTime = inc.timestamp.substring(11, 16);
        }

        state.computeMood();
        EventBus::instance().publish(EventType::INCIDENT_RECEIVED, nullptr);
        return;
    }

    // ─── Commands ───────────────────────────────────────
    if (strcmp(topic, Config::TOPIC_COMMANDS) == 0) {
        EventBus::instance().publish(EventType::COMMAND_RECEIVED, (void*)payload);
    }
}
