# Architecture — Infra Tamagotchi

## System Overview

```
┌──────────────────────────────────────────────────────────────┐
│                     AWS Infrastructure                        │
│  EC2 (Backend) ──┐                                           │
│  RDS (Database) ──┤──→ CloudWatch Alarms ──→ Webhook (n8n)  │
│  Redis/Workers ──┘                                           │
└──────────────────────────────────────────────────────────────┘
                                                    │
                                                    ▼
┌──────────────────────────────────────────────────────────────┐
│                         n8n Hub                               │
│                                                               │
│  Webhook ──→ Transform ──→ MQTT Publish                      │
│  Schedule ──→ Metrics Query ──→ MQTT Publish                 │
│  Schedule ──→ Heartbeat ──→ MQTT Publish                     │
└──────────────────────────────────────────────────────────────┘
                                                    │
                                                    ▼
┌──────────────────────────────────────────────────────────────┐
│                      MQTT Broker                              │
│                  (Mosquitto / HiveMQ)                         │
│                                                               │
│  Topics:                                                      │
│    infra/events          (incidents + recovery)               │
│    infra/metrics         (CPU, RAM, Disk, Net)                │
│    infra/heartbeat       (alive signal)                       │
│    infra/device/cardputer/commands  (remote control)          │
│    infra/device/cardputer/status    (device telemetry)        │
└──────────────────────────────────────────────────────────────┘
                          │                 ▲
                          ▼                 │
┌──────────────────────────────────────────────────────────────┐
│               M5Stack Cardputer (ESP32-S3)                    │
│                                                               │
│  ┌─────────────────────────────────────────────────────────┐ │
│  │  Communication Layer                                     │ │
│  │  WifiManager ←→ MqttManager ←→ ConnectionWatcher        │ │
│  └───────────────────────┬─────────────────────────────────┘ │
│                          │                                    │
│  ┌───────────────────────▼─────────────────────────────────┐ │
│  │  Event Layer (EventBus)                                  │ │
│  │  Pub/Sub for all internal events                         │ │
│  └───────────────────────┬─────────────────────────────────┘ │
│                          │                                    │
│  ┌───────────────────────▼─────────────────────────────────┐ │
│  │  State Machine (AppState)                                │ │
│  │  TamagotchiMood ← computeMood() ← ServiceStatus[]       │ │
│  └───────────────────────┬─────────────────────────────────┘ │
│              ┌───────────┼───────────┐                       │
│              ▼           ▼           ▼                       │
│  ┌─────────────┐ ┌────────────┐ ┌──────────────┐           │
│  │  UI Layer   │ │Audio Layer │ │ Input Layer   │           │
│  │ScreenManager│ │SoundManager│ │KeyboardManager│           │
│  │ Animations  │ │            │ │               │           │
│  └─────────────┘ └────────────┘ └──────────────┘           │
│                                                               │
│  ┌─────────────────────────────────────────────────────────┐ │
│  │  Storage Layer                                           │ │
│  │  IncidentBuffer (circular, last 20)                      │ │
│  └─────────────────────────────────────────────────────────┘ │
└──────────────────────────────────────────────────────────────┘
```

---

## Firmware Layers

### 1. Device Layer
- **M5Cardputer** initialization (display, speaker, keyboard)
- Hardware abstraction via M5Unified

### 2. Communication Layer
- **WifiManager** — WiFi STA connection, auto-reconnect
- **MqttManager** — MQTT client (PubSubClient), subscribe/publish, JSON parsing
- **ConnectionWatcher** — Heartbeat timeout detection, periodic mood recompute

### 3. Event Layer
- **EventBus** — Singleton pub/sub system
- Events: INCIDENT_RECEIVED, RECOVERY_RECEIVED, METRICS_RECEIVED, HEARTBEAT_RECEIVED, WIFI_CONNECTED, WIFI_DISCONNECTED, MQTT_CONNECTED, MQTT_DISCONNECTED, HEARTBEAT_TIMEOUT, KEY_PRESSED, MUTE_TOGGLED, STATE_CHANGED, SCREEN_CHANGED, COMMAND_RECEIVED

### 4. State Machine
- **AppState** — Global state singleton
- **TamagotchiMood** — HEALTHY, WARNING, CRITICAL, RECOVERING, OFFLINE
- **ServiceStatus[]** — Per-service health tracking (up to 8 services)
- **computeMood()** — Derives mood from service states + connectivity

### 5. Domain Layer
- **Incident** — Event data structure with type, level, service, title, message, timestamp
- **InfraMetrics** — CPU, RAM, Disk, Net snapshot
- **TamagotchiState** — Mood enums, face mappings, color mappings

### 6. UI Layer
- **ScreenManager** — Double-buffered rendering with M5Canvas (sprite-based, flicker-free)
- **Animations** — Breathing, blink, bounce, shake, flash, sparkle
- Screens: Main, Metrics, History, Detail, Offline

### 7. Audio Layer
- **SoundManager** — Non-blocking tone sequencer
- Sounds: warning beep, critical alarm, recovery chime, connected beep, key click
- Mute support

### 8. Input Layer
- **KeyboardManager** — M5Cardputer keyboard polling
- Key mapping: H=History, M=Metrics, S=Mute, I=Main, R=Reconnect, D=Detail

### 9. Storage Layer
- **IncidentBuffer** — Circular buffer, last 20 incidents, ordered by recency

---

## Data Flow

```
MQTT Message Arrives
  │
  ▼
MqttManager.onMessage()
  │
  ├─ Parse JSON (ArduinoJson)
  │
  ├─ type == "heartbeat"
  │   └─ Update lastHeartbeat → EventBus::HEARTBEAT_RECEIVED
  │
  ├─ type == "metrics"
  │   └─ Update latestMetrics → EventBus::METRICS_RECEIVED
  │
  ├─ type == "incident"
  │   ├─ Update ServiceStatus
  │   ├─ Push to IncidentBuffer
  │   ├─ Update lastEvent
  │   ├─ computeMood()
  │   └─ EventBus::INCIDENT_RECEIVED
  │       ├─ SoundManager plays alarm
  │       └─ Animations trigger flash/shake
  │
  └─ type == "recovery"
      ├─ Update ServiceStatus → OK
      ├─ Push to IncidentBuffer
      ├─ computeMood()
      └─ EventBus::RECOVERY_RECEIVED
          ├─ SoundManager plays chime
          └─ Animations trigger sparkle
```

---

## Memory Budget (ESP32-S3)

| Component | Estimated RAM |
|-----------|--------------|
| M5Canvas (240×135×16bit) | ~64 KB |
| IncidentBuffer (20 items) | ~4 KB |
| MQTT receive buffer | 1 KB |
| AppState + services | ~1 KB |
| ArduinoJson document | ~1 KB |
| Stack + overhead | ~30 KB |
| **Total** | **~101 KB** |

Available PSRAM: 2-8 MB (more than sufficient)

---

## Files

```
src/
├── main.cpp                    Entry point, orchestrator
├── core/
│   ├── AppState.h/cpp          Global state singleton
│   ├── Config.h                Compile-time configuration
│   └── EventBus.h/cpp          Pub/sub event system
├── infra/
│   ├── WifiManager.h/cpp       WiFi connection management
│   ├── MqttManager.h/cpp       MQTT client + JSON parsing
│   └── ConnectionWatcher.h/cpp Heartbeat watchdog
├── domain/
│   ├── Incident.h              Incident data struct
│   ├── Metrics.h               Metrics data struct
│   └── TamagotchiState.h/cpp   Mood/level enums + helpers
├── ui/
│   ├── ScreenManager.h/cpp     Screen rendering engine
│   └── Animations.h/cpp        Animation system
├── audio/
│   └── SoundManager.h/cpp      Non-blocking tone sequencer
├── input/
│   └── KeyboardManager.h/cpp   Keyboard input handler
└── storage/
    └── IncidentBuffer.h/cpp    Circular incident storage
```
