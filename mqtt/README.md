# MQTT Broker — Infra Tamagotchi

Servidor Mosquitto MQTT containerizado com autenticação por usuário/senha e ACL por tópico.

## Setup

### 1. Configurar senhas

```bash
cd mqtt

# Copiar e editar .env com suas senhas
cp .env.example .env
# edite o .env com senhas seguras

# Gerar arquivo de senhas
bash setup.sh
```

### 2. Subir o broker

```bash
docker compose up -d
```

O broker estará disponível em:
- **MQTT (TCP)**: `localhost:1883`
- **WebSocket**: `localhost:9001`

### 3. Configurar o Cardputer

Edite `src/core/Config.h` no firmware:

```cpp
constexpr const char* MQTT_USER = "cardputer";
constexpr const char* MQTT_PASS = "sua_senha_cardputer";
```

### 4. Configurar o n8n

No node MQTT do n8n, use as credenciais:
- **User**: `n8n`
- **Password**: a senha definida em `MQTT_N8N_PASS`

## Testar conexão

```bash
# Subscriber (terminal 1)
docker exec infra-tamagotchi-mqtt mosquitto_sub \
  -u admin -P SUA_SENHA_ADMIN -t "infra/#" -v

# Publisher (terminal 2)
docker exec infra-tamagotchi-mqtt mosquitto_pub \
  -u n8n -P SUA_SENHA_N8N -t "infra/heartbeat" \
  -m '{"type":"heartbeat","service":"infra","status":"alive","timestamp":"2026-03-06T21:00:00Z"}'
```

## Usuários e ACL

| Usuário | Permissão | Tópicos |
|---------|-----------|---------|
| `cardputer` | read | `infra/events`, `infra/metrics`, `infra/heartbeat`, `infra/device/cardputer/commands` |
| `cardputer` | write | `infra/device/cardputer/status` |
| `n8n` | write | `infra/events`, `infra/metrics`, `infra/heartbeat`, `infra/device/cardputer/commands` |
| `n8n` | read | `infra/device/cardputer/status` |
| `admin` | readwrite | `infra/#`, `$SYS/#` |

## Logs

```bash
docker logs -f infra-tamagotchi-mqtt
```

## Estrutura

```
mqtt/
├── Dockerfile
├── docker-compose.yml
├── setup.sh              # Gera o arquivo de senhas
├── .env.example           # Template de variáveis
├── README.md
└── config/
    ├── mosquitto.conf     # Configuração principal (auth + ACL ativos)
    ├── acl.conf           # Permissões por tópico/usuário
    └── passwd             # Gerado pelo setup.sh (NÃO commitar)
```
