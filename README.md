# 🐾 Infra Tamagotchi

> A living, physical infrastructure monitor running on M5Stack Cardputer.

Your infrastructure as a **digital organism** — it reacts, emotes, and alerts you in real-time.

```
╔══════════════════════╗
    INFRA TAMAGOTCHI

        (^_^)

API        OK
DB         OK
REDIS      WARN
WORKER     DOWN

LAST EVENT
Worker crash       12:41

● MQTT ONLINE
╚══════════════════════╝
```

---

## Overview

Infra Tamagotchi transforms your M5Stack Cardputer into an elegant, real-time infrastructure health monitor. It connects to your existing AWS → n8n pipeline via MQTT and displays:

- **Animated character** that reflects infrastructure health
- **Service status board** with per-service tracking
- **Metrics dashboard** (CPU, RAM, Disk, Network)
- **Incident history** with circular buffer (last 20)
- **Sound alerts** (warning beeps, critical alarms, recovery chimes)
- **Keyboard navigation** for hands-on interaction

---

## Hardware

**M5Stack Cardputer (ESP32-S3)**
- 240×135 IPS display
- Built-in keyboard
- Speaker
- WiFi
- USB-C
- Optional battery

---

## Pipeline

```
AWS CloudWatch → Webhook (n8n) → Transform → MQTT Broker → Cardputer
```

The n8n hub already receives AWS events. This project only adds the MQTT publish step and the Cardputer firmware.

---

## Quick Start

### 1. Install PlatformIO

```bash
pip install platformio
# or install PlatformIO IDE extension for VS Code
```

### 2. Configure

Edit `src/core/Config.h`:

```cpp
constexpr const char* WIFI_SSID     = "YourWiFi";
constexpr const char* WIFI_PASSWORD = "YourPassword";
constexpr const char* MQTT_BROKER   = "192.168.1.100";
constexpr uint16_t    MQTT_PORT     = 1883;
```

### 3. Build & Flash

```bash
cd infra-tamagotchi
pio run -t upload
pio device monitor  # optional: watch serial output
```

### 4. Set up MQTT Broker

Install Mosquitto (or use a cloud MQTT service):

```bash
sudo apt install mosquitto mosquitto-clients
sudo systemctl enable mosquitto
```

### 5. Configure n8n

See [docs/N8N_INTEGRATION.md](docs/N8N_INTEGRATION.md) for detailed workflow setup.

### 6. Test with manual events

```bash
# Send a test incident
mosquitto_pub -h YOUR_BROKER -t "infra/events" -m \
  '{"type":"incident","level":"critical","service":"api","title":"API down","message":"Health check failed","timestamp":"2026-03-06T21:00:00Z","persistent":true}'

# Send recovery
mosquitto_pub -h YOUR_BROKER -t "infra/events" -m \
  '{"type":"recovery","level":"ok","service":"api","title":"API recovered","timestamp":"2026-03-06T21:03:00Z"}'

# Send metrics
mosquitto_pub -h YOUR_BROKER -t "infra/metrics" -m \
  '{"type":"metrics","cpu":45,"ram":72,"disk":61,"net":"8.3MB/s","timestamp":"2026-03-06T21:05:00Z"}'

# Send heartbeat
mosquitto_pub -h YOUR_BROKER -t "infra/heartbeat" -m \
  '{"type":"heartbeat","service":"infra","status":"alive","timestamp":"2026-03-06T21:05:30Z"}'
```

---

## Keyboard Controls

| Key | Action |
|-----|--------|
| `I` | Main screen (home) |
| `H` | Incident history |
| `M` | Metrics dashboard |
| `D` | Incident detail view |
| `S` | Toggle mute |
| `R` | Force MQTT reconnect |

---

## Tamagotchi Moods

| Mood | Face | Trigger |
|------|------|---------|
| Healthy | `(^_^)` | All services OK |
| Warning | `(*_*)` | At least one service has a warning |
| Critical | `(x_x)` | At least one service is down |
| Recovering | `(^_^)'` | Service transitioning from incident to OK |
| Offline | `(-_-) zzZ` | No WiFi, MQTT, or heartbeat timeout |

---

## Animations

- **Idle breathing** — Gentle vertical oscillation (always active)
- **Blink** — Random eye-close animation (3-7s interval)
- **Bounce** — Happy bounce when healthy
- **Warning shake** — Horizontal shake on warning events
- **Critical flash** — Screen flashes red on critical events
- **Recovery sparkle** — Ascending sparkle particles on recovery
- **Offline sleep** — Slow breathing with `zzZ`

---

## Sound Alerts

| Event | Sound |
|-------|-------|
| Warning | Short descending beep |
| Critical | Rapid alternating alarm (6 tones) |
| Recovery | Ascending major chord chime |
| Connected | Rising two-tone beep |
| Key press | Quick click |

Press `S` to toggle mute.

---

## Screens

### Main Screen
Character + service status board + last event + connection footer.

### Metrics Screen (`M`)
CPU, RAM, Disk progress bars with color-coded thresholds. Network throughput.

### History Screen (`H`)
Scrollable list of last 20 incidents with color indicators and timestamps.

### Detail Screen (`D`)
Full incident detail: type badge, service, title, message, timestamp.

### Offline Screen
Sleeping character with WiFi/MQTT status and reconnect hint.

---

## MQTT Topics

| Topic | Direction | Description |
|-------|-----------|-------------|
| `infra/events` | → Device | Incidents + recovery |
| `infra/metrics` | → Device | CPU/RAM/Disk/Net |
| `infra/heartbeat` | → Device | Alive signal |
| `infra/device/cardputer/commands` | → Device | Remote commands |
| `infra/device/cardputer/status` | ← Device | Device telemetry |

See [docs/MQTT_CONTRACTS.md](docs/MQTT_CONTRACTS.md) for full payload specs.

---

## Project Structure

```
src/
├── main.cpp                    # Entry point
├── core/
│   ├── AppState.h/cpp          # Global state
│   ├── Config.h                # Configuration
│   └── EventBus.h/cpp          # Event system
├── infra/
│   ├── WifiManager.h/cpp       # WiFi management
│   ├── MqttManager.h/cpp       # MQTT + JSON parsing
│   └── ConnectionWatcher.h/cpp # Heartbeat watchdog
├── domain/
│   ├── Incident.h              # Incident struct
│   ├── Metrics.h               # Metrics struct
│   └── TamagotchiState.h/cpp   # Mood/level helpers
├── ui/
│   ├── ScreenManager.h/cpp     # Rendering engine
│   └── Animations.h/cpp        # Animation system
├── audio/
│   └── SoundManager.h/cpp      # Sound sequencer
├── input/
│   └── KeyboardManager.h/cpp   # Keyboard handler
└── storage/
    └── IncidentBuffer.h/cpp    # Circular buffer

docs/
├── ARCHITECTURE.md             # System architecture
├── MQTT_CONTRACTS.md           # Event payload specs
├── N8N_INTEGRATION.md          # n8n workflow guide
└── FUTURE_INTEGRATIONS.md      # Expansion roadmap
```

---

## Documentation

- [Architecture](docs/ARCHITECTURE.md) — System design, layers, data flow
- [MQTT Contracts](docs/MQTT_CONTRACTS.md) — Topic and payload specifications
- [n8n Integration](docs/N8N_INTEGRATION.md) — Step-by-step n8n workflow setup
- [Future Integrations](docs/FUTURE_INTEGRATIONS.md) — Prometheus, Grafana, GitHub Actions, etc.

---

## Dependencies

| Library | Version | Purpose |
|---------|---------|---------|
| M5Cardputer | ^1.0.2 | Hardware abstraction |
| M5Unified | ^0.1.16 | Unified M5Stack API |
| M5GFX | ^0.1.16 | Display graphics |
| PubSubClient | ^2.8 | MQTT client |
| ArduinoJson | ^7.0.4 | JSON parsing |

---

## License

MIT
