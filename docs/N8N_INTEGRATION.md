# n8n Integration Guide — Infra Tamagotchi

## Overview

### Architecture

```
CloudWatch Alarm → SNS → Lambda (cloudAlertsDispatcher) → n8n Webhook → MQTT → Cardputer
```

The **Lambda** handles all event normalization (service extraction, severity mapping,
message formatting). n8n acts only as a **webhook-to-MQTT bridge** — no transformation needed.

### Why this design?

- **Single source of truth**: normalization logic lives in `n8n.channel.ts`, not scattered across n8n Code nodes
- **Testable**: Lambda code has unit tests; n8n Code nodes don't
- **Maintainable**: adding new alarm types requires only a Lambda deploy, not editing n8n workflows
- **Simple n8n workflow**: 4 nodes, zero custom code

---

## Prerequisites

### 1. MQTT Credentials

Create an MQTT credential in n8n:
- **Name**: `MQTT n8n`
- **Protocol**: `mqtt://`
- **Host**: Your MQTT broker IP/hostname
- **Port**: `1883`
- **Username**: `n8n`
- **Password**: As configured on your broker

### 2. Lambda Configuration (SSM)

Add the n8n channel to the SSM parameter `/falecomigo/cloud-alerts/config`:

```json
{
  "n8n": {
    "enabled": true,
    "webhookUrl": "https://your-n8n.com/webhook/infra-tamagotchi",
    "webhookSecret": "your-shared-secret"
  }
}
```

---

## Workflow 1: CloudWatch Alerts → Tamagotchi Events (via Lambda)

### Flow

```
Webhook (POST) → Code (extract body) → MQTT (dynamic topic) → Respond to Webhook
```

> **4 nodes, zero transformation logic.** The Lambda already sends the payload
> in Tamagotchi MQTT format with the target topic included.

### Payload received from Lambda

```json
{
  "topic": "infra/events",
  "type": "incident",
  "level": "critical",
  "service": "api",
  "title": "API HealthCheck Failed",
  "message": "Threshold crossed | Metrica: AWS/EC2/CPUUtilization | ...",
  "timestamp": "2026-03-07T03:26:54.687Z",
  "persistent": true
}
```

### Node 1: Webhook

- **Method**: POST
- **Path**: `/infra-tamagotchi`
- **Response Mode**: "Using Respond to Webhook node"

### Node 2: Code (extract body)

```javascript
// The Lambda already formats the Tamagotchi event.
// We just extract body from the webhook request.
return items.map(item => ({
  json: item.json.body
}));
```

> **Por que esse node?** O webhook do n8n encapsula o POST body dentro de
> `$json.body`. Sem esse Code, o MQTT node enviaria `{"headers":...,"body":...}`
> em vez do payload limpo.

### Node 3: MQTT

- **Topic**: `{{ $json.topic }}` ← dinâmico, vem no payload
- **QoS**: 1
- **Credentials**: `MQTT n8n`

> O campo `topic` extra no JSON não afeta o firmware — ArduinoJson ignora campos desconhecidos.

### Node 4: Respond to Webhook

- **Response Code**: 200
- **Options**: default

### Importable Workflow JSON

```json
{
  "nodes": [
    {
      "parameters": {
        "httpMethod": "POST",
        "path": "infra-tamagotchi",
        "responseMode": "responseNode",
        "options": {}
      },
      "type": "n8n-nodes-base.webhook",
      "typeVersion": 2.1,
      "position": [-160, -80],
      "id": "webhook-01",
      "name": "Webhook"
    },
    {
      "parameters": {
        "jsCode": "return items.map(item => ({\n  json: item.json.body\n}));"
      },
      "type": "n8n-nodes-base.code",
      "typeVersion": 2,
      "position": [100, -80],
      "id": "code-01",
      "name": "Extract Body"
    },
    {
      "parameters": {
        "topic": "={{ $json.topic }}",
        "options": { "qos": 1 }
      },
      "type": "n8n-nodes-base.mqtt",
      "typeVersion": 1,
      "position": [360, -80],
      "id": "mqtt-01",
      "name": "MQTT Publish",
      "credentials": {
        "mqtt": {
          "id": "YOUR_CREDENTIAL_ID",
          "name": "MQTT n8n"
        }
      }
    },
    {
      "parameters": { "options": {} },
      "type": "n8n-nodes-base.respondToWebhook",
      "typeVersion": 1.5,
      "position": [620, -80],
      "id": "respond-01",
      "name": "Respond to Webhook"
    }
  ],
  "connections": {
    "Webhook": {
      "main": [[{ "node": "Extract Body", "type": "main", "index": 0 }]]
    },
    "Extract Body": {
      "main": [[{ "node": "MQTT Publish", "type": "main", "index": 0 }]]
    },
    "MQTT Publish": {
      "main": [[{ "node": "Respond to Webhook", "type": "main", "index": 0 }]]
    }
  }
}
```

---

## Workflow 2: EC2 Metrics → Tamagotchi Dashboard

### Flow

```
Schedule Trigger (every 60s) → HTTP Request (CloudWatch) → Code (Transform) → MQTT Publish
```

> Este workflow roda independente da Lambda. Ele consulta métricas diretamente
> do CloudWatch e publica no formato esperado pelo Cardputer.

### Node 1: Schedule Trigger

- **Interval**: Every 60 seconds

### Node 2: HTTP Request (CloudWatch GetMetricData)

Use o AWS node ou HTTP Request para consultar:
- **CPUUtilization** (EC2)
- **MemoryUtilization** (CloudWatch Agent)
- **DiskSpaceUtilization** (CloudWatch Agent)
- **NetworkIn/NetworkOut** (EC2)

### Node 3: Code (Transform to Metrics)

```javascript
const data = $input.first().json;

return [{
  json: {
    type: 'metrics',
    cpu: Math.round(data.CPUUtilization || 0),
    ram: Math.round(data.MemoryUtilization || 0),
    disk: Math.round(data.DiskSpaceUtilization || 0),
    net: data.NetworkIn
      ? (data.NetworkIn / 1024 / 1024).toFixed(1) + 'MB/s'
      : '0MB/s',
    timestamp: new Date().toISOString(),
  }
}];
```

### Node 4: MQTT Publish

- **Topic**: `infra/metrics`
- **QoS**: 0
- **Credentials**: `MQTT n8n`

---

## Workflow 3: Heartbeat

### Flow

```
Schedule Trigger (every 30s) → Code → MQTT Publish
```

> O heartbeat prova que o pipeline de monitoramento está vivo.
> Se o Cardputer não receber heartbeat por 90s (e não houver incidentes ativos),
> ele entra em modo OFFLINE.

### Node 1: Schedule Trigger

- **Interval**: Every 30 seconds

### Node 2: Code

```javascript
return [{
  json: {
    type: 'heartbeat',
    service: 'infra',
    status: 'alive',
    timestamp: new Date().toISOString(),
  }
}];
```

### Node 3: MQTT Publish

- **Topic**: `infra/heartbeat`
- **QoS**: 0
- **Credentials**: `MQTT n8n`

---

## MQTT Broker Setup

O broker Mosquitto roda via Docker Compose. Veja `mqtt/` na raiz do projeto.

```bash
cd mqtt
cp .env.example .env    # editar credenciais
./setup.sh              # gera passwd e ACL
docker compose up -d
```

### Usuários configurados

| Usuário      | Permissão                                     |
|-------------|-----------------------------------------------|
| `cardputer` | Subscribe em `infra/#`, publish em `infra/device/#` |
| `n8n`       | Publish em `infra/#`                          |
| `admin`     | Full access (gerenciamento)                   |

### Portas

| Porta | Protocolo |
|-------|-----------|
| 1883  | MQTT TCP  |
| 9001  | WebSocket |

---

## Testing

### Publish test events via mosquitto_pub

```bash
BROKER="your-broker-ip"
USER="n8n"
PASS="your-n8n-password"

# Incident
mosquitto_pub -h $BROKER -u $USER -P $PASS -t "infra/events" \
  -m '{"type":"incident","level":"critical","service":"api","title":"API down","message":"Health check failed","timestamp":"2026-03-07T00:00:00Z","persistent":true}'

# Recovery
mosquitto_pub -h $BROKER -u $USER -P $PASS -t "infra/events" \
  -m '{"type":"recovery","level":"ok","service":"api","title":"API recovered","timestamp":"2026-03-07T00:03:00Z"}'

# Metrics
mosquitto_pub -h $BROKER -u $USER -P $PASS -t "infra/metrics" \
  -m '{"type":"metrics","cpu":45,"ram":72,"disk":61,"net":"8.3MB/s","timestamp":"2026-03-07T00:05:00Z"}'

# Heartbeat
mosquitto_pub -h $BROKER -u $USER -P $PASS -t "infra/heartbeat" \
  -m '{"type":"heartbeat","service":"infra","status":"alive","timestamp":"2026-03-07T00:05:30Z"}'
```

### Verificar no broker

```bash
# Monitor all infra topics
mosquitto_sub -h $BROKER -u admin -P $PASS -t "infra/#" -v
```

---

## Troubleshooting

| Sintoma | Causa provável | Solução |
|---------|----------------|---------|
| Lambda timeout ao buscar config | Lambda dentro de VPC sem NAT | Remover VPC override em `functions.ts` |
| n8n envia mas Cardputer não reage | Body encapsulado em `{"json":{...}}` | Usar Code node para extrair `$json.body` |
| Cardputer conecta mas mood = OFFLINE | Heartbeat timeout (90s sem heartbeat) | Ativar Workflow 3 (Heartbeat) |
| MQTT publish falha no n8n | Credenciais ou ACL incorretas | Verificar usuário `n8n` no `passwd` e `acl` |
