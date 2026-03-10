#include <Arduino.h>
#include <M5Cardputer.h>
#include <ArduinoJson.h>

#include "core/Config.h"
#include "core/AppState.h"
#include "core/EventBus.h"
#include "infra/WifiManager.h"
#include "infra/MqttManager.h"
#include "infra/ConnectionWatcher.h"
#include "ui/ScreenManager.h"
#include "audio/SoundManager.h"
#include "audio/VoiceChatManager.h"
#include "input/KeyboardManager.h"

// ─── Global instances ──────────────────────────────────
static WifiManager       wifiMgr;
static MqttManager       mqttMgr;
static ConnectionWatcher connWatch;
static ScreenManager     screenMgr;
static SoundManager      soundMgr;
static VoiceChatManager  voiceMgr;
static KeyboardManager   kbMgr;

// ─── Voice push-to-talk state ─────────────────────────
static bool vKeyHeld = false;

// ─── Status publisher ──────────────────────────────────
static unsigned long lastStatusPublish = 0;

void publishDeviceStatus() {
    if (millis() - lastStatusPublish < Config::STATUS_PUBLISH_MS) return;
    lastStatusPublish = millis();

    if (!mqttMgr.isConnected()) return;

    AppState& state = AppState::instance();

    JsonDocument doc;
    doc["device"]  = Config::DEVICE_NAME;
    doc["wifi"]    = state.wifiConnected;
    doc["mqtt"]    = state.mqttConnected;
    doc["screen"]  = state.currentScreen;
    doc["muted"]   = state.muted;
    doc["uptime"]  = state.uptime;
    doc["mood"]    = moodToLabel(state.mood);

    char buffer[256];
    serializeJson(doc, buffer, sizeof(buffer));
    mqttMgr.publish(Config::TOPIC_STATUS, buffer);
}

// ─── Event handlers ────────────────────────────────────
void setupEventHandlers() {
    EventBus& bus = EventBus::instance();

    // Audio reactions to events
    bus.subscribe(EventType::INCIDENT_RECEIVED, [](void*) {
        AppState& state = AppState::instance();
        if (state.mood == TamagotchiMood::CRITICAL) {
            soundMgr.playCriticalAlarm();
            screenMgr.animations().triggerCriticalFlash();
        } else if (state.mood == TamagotchiMood::WARNING) {
            soundMgr.playWarningBeep();
            screenMgr.animations().triggerWarningShake();
        }
    });

    bus.subscribe(EventType::RECOVERY_RECEIVED, [](void*) {
        soundMgr.playRecoveryChime();
        screenMgr.animations().triggerRecoverySparkle();
    });

    bus.subscribe(EventType::BROKER_CONNECTED, [](void*) {
        soundMgr.playConnectedBeep();
    });

    bus.subscribe(EventType::HEARTBEAT_TIMEOUT, [](void*) {
        soundMgr.playWarningBeep();
    });

    // Keyboard navigation
    bus.subscribe(EventType::KEY_PRESSED, [](void* data) {
        if (!data) return;
        char key = *((char*)data);

        soundMgr.playKeyClick();

        switch (key) {
            case 'I':  // Main screen
            case 'i':
                screenMgr.switchTo(ScreenId::MAIN);
                break;

            case 'H':  // History
            case 'h':
                screenMgr.switchTo(ScreenId::HISTORY);
                break;

            case 'M':  // Metrics
            case 'm':
                screenMgr.switchTo(ScreenId::METRICS);
                break;

            case 'D':  // Detail (latest incident)
            case 'd':
                screenMgr.switchTo(ScreenId::DETAIL);
                break;

            case 'S':  // Toggle mute
            case 's':
                soundMgr.toggleMute();
                AppState::instance().muted = soundMgr.isMuted();
                EventBus::instance().publish(EventType::MUTE_TOGGLED);
                break;

            case 'V':  // Voice chat screen + start recording
            case 'v':
                if (screenMgr.current() != ScreenId::CHAT) {
                    screenMgr.switchTo(ScreenId::CHAT);
                }
                if (!vKeyHeld) {
                    vKeyHeld = true;
                    voiceMgr.startRecording();
                }
                break;

            case 'R':  // Reconnect MQTT
            case 'r':
                mqttMgr.reconnect();
                break;

            default:
                break;
        }
    });
}

// ─── Boot splash ───────────────────────────────────────
void showBootSplash() {
    M5Cardputer.Display.fillScreen(TFT_BLACK);
    M5Cardputer.Display.setTextDatum(MC_DATUM);

    M5Cardputer.Display.setTextSize(2);
    M5Cardputer.Display.setTextColor(TFT_GREEN);
    M5Cardputer.Display.drawString("INFRA", Config::SCREEN_WIDTH / 2, 35);

    M5Cardputer.Display.setTextColor(TFT_CYAN);
    M5Cardputer.Display.drawString("TAMAGOTCHI", Config::SCREEN_WIDTH / 2, 60);

    M5Cardputer.Display.setTextSize(1);
    M5Cardputer.Display.setTextColor(TFT_DARKGREY);
    M5Cardputer.Display.drawString("v1.0.0", Config::SCREEN_WIDTH / 2, 85);

    M5Cardputer.Display.setTextColor(TFT_WHITE);
    M5Cardputer.Display.drawString("Connecting...", Config::SCREEN_WIDTH / 2, 110);

    M5Cardputer.Display.setTextDatum(TL_DATUM);
}

// ═══════════════════════════════════════════════════════
// SETUP
// ═══════════════════════════════════════════════════════
void setup() {
    auto cfg = M5.config();
    M5Cardputer.begin(cfg);

    Serial.begin(115200);
    Serial.println("\n[BOOT] Infra Tamagotchi v1.0.0");

    M5Cardputer.Display.setRotation(1);
    M5Cardputer.Display.setBrightness(80);

    showBootSplash();

    // Initialize subsystems
    wifiMgr.begin();
    delay(2000);  // Give WiFi time to connect

    mqttMgr.begin();
    connWatch.begin();
    screenMgr.begin();
    soundMgr.begin();
    voiceMgr.begin();
    kbMgr.begin();

    screenMgr.setVoiceChatManager(&voiceMgr);
    setupEventHandlers();

    // Initial state
    AppState::instance().uptime = 0;
    AppState::instance().lastHeartbeat = millis();

    Serial.println("[BOOT] All subsystems initialized");
    soundMgr.playConnectedBeep();
}

// ═══════════════════════════════════════════════════════
// LOOP
// ═══════════════════════════════════════════════════════
void loop() {
    M5Cardputer.update();

    wifiMgr.loop();
    mqttMgr.loop();
    connWatch.loop();
    kbMgr.loop();
    voiceMgr.loop();
    soundMgr.loop();
    screenMgr.loop();

    // Push-to-talk: detect key release
    if (vKeyHeld && voiceMgr.getState() == VoiceChatState::RECORDING) {
        // Check if V is still held
        if (M5Cardputer.Keyboard.isChange()) {
            Keyboard_Class::KeysState ks = M5Cardputer.Keyboard.keysState();
            bool vStillPressed = false;
            for (auto c : ks.word) {
                if (c == 'v' || c == 'V') vStillPressed = true;
            }
            if (!vStillPressed) {
                vKeyHeld = false;
                voiceMgr.stopAndSend();
            }
        }
    }

    publishDeviceStatus();

    delay(1);  // Yield to RTOS
}
