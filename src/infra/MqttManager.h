#pragma once

#include <Arduino.h>
#include <WiFiClient.h>
#include <PubSubClient.h>

class MqttManager {
public:
    void begin();
    void loop();
    bool isConnected();
    void publish(const char* topic, const char* payload);
    void reconnect();

private:
    void onMessage(char* topic, byte* payload, unsigned int length);
    void subscribe();
    void processPayload(const char* topic, const char* payload);

    WiFiClient _wifiClient;
    PubSubClient _mqttClient;
    unsigned long _lastAttempt = 0;
    bool _wasConnected = false;
};
