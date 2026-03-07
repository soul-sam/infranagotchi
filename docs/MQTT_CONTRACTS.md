# MQTT Event Contracts — Infra Tamagotchi

## Topics

| Topic | Direction | Description |
|-------|-----------|-------------|
| `infra/events` | n8n → Cardputer | Incidents and recovery events |
| `infra/metrics` | n8n → Cardputer | Infrastructure metrics (CPU, RAM, Disk, Net) |
| `infra/heartbeat` | n8n → Cardputer | Periodic heartbeat signal |
| `infra/device/cardputer/commands` | n8n → Cardputer | Remote commands to the device |
| `infra/device/cardputer/status` | Cardputer → n8n | Device status telemetry |

---

## Event Payloads

### Incident Event

Published to `infra/events` when an infrastructure issue is detected.

```json
{
  "type": "incident",
  "level": "critical",
  "service": "api",
  "title": "API fora do ar",
  "message": "Healthcheck falhou 3x consecutivas",
  "timestamp": "2026-03-06T21:00:00Z",
  "persistent": true
}
```

| Field | Type | Required | Description |
|-------|------|----------|-------------|
| `type` | string | yes | Always `"incident"` |
| `level` | string | yes | `"warning"` or `"critical"` |
| `service` | string | yes | Service identifier (e.g. `api`, `db`, `redis`, `worker`) |
| `title` | string | yes | Short description |
| `message` | string | no | Detailed description |
| `timestamp` | string | yes | ISO 8601 UTC |
| `persistent` | boolean | no | If true, stays until explicit recovery |

---

### Recovery Event

Published to `infra/events` when a service recovers.

```json
{
  "type": "recovery",
  "service": "api",
  "level": "ok",
  "title": "API recuperada",
  "timestamp": "2026-03-06T21:03:00Z"
}
```

| Field | Type | Required | Description |
|-------|------|----------|-------------|
| `type` | string | yes | Always `"recovery"` |
| `level` | string | yes | Always `"ok"` |
| `service` | string | yes | Same identifier used in incident |
| `title` | string | yes | Recovery description |
| `timestamp` | string | yes | ISO 8601 UTC |

---

### Metrics Event

Published to `infra/metrics` with periodic infrastructure stats.

```json
{
  "type": "metrics",
  "cpu": 31,
  "ram": 67,
  "disk": 72,
  "net": "13MB/s",
  "timestamp": "2026-03-06T21:05:00Z"
}
```

| Field | Type | Required | Description |
|-------|------|----------|-------------|
| `type` | string | yes | Always `"metrics"` |
| `cpu` | number | yes | CPU usage percentage (0-100) |
| `ram` | number | yes | RAM usage percentage (0-100) |
| `disk` | number | yes | Disk usage percentage (0-100) |
| `net` | string | yes | Network throughput (human-readable) |
| `timestamp` | string | yes | ISO 8601 UTC |

---

### Heartbeat Event

Published to `infra/heartbeat` every 30-60 seconds.

```json
{
  "type": "heartbeat",
  "service": "infra",
  "status": "alive",
  "timestamp": "2026-03-06T21:05:30Z"
}
```

| Field | Type | Required | Description |
|-------|------|----------|-------------|
| `type` | string | yes | Always `"heartbeat"` |
| `service` | string | yes | Source identifier |
| `status` | string | yes | Always `"alive"` |
| `timestamp` | string | yes | ISO 8601 UTC |

---

### Device Status (Published by Cardputer)

Published to `infra/device/cardputer/status` every 30 seconds.

```json
{
  "device": "cardputer-01",
  "wifi": true,
  "mqtt": true,
  "screen": "main",
  "muted": false,
  "uptime": 3820,
  "mood": "HEALTHY"
}
```

---

### Remote Commands

Published to `infra/device/cardputer/commands` to control the device.

```json
{
  "command": "mute",
  "value": true
}
```

Supported commands:
- `mute` — Mute/unmute the device
- `screen` — Switch screen (`main`, `metrics`, `history`)
- `brightness` — Set display brightness (0-255)
- `reboot` — Restart the device
