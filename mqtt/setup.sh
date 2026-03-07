#!/bin/bash
# ═══════════════════════════════════════════════════════
# Setup script — Gera o arquivo de senhas do Mosquitto
# ═══════════════════════════════════════════════════════

set -e

PASSWD_FILE="./config/passwd"

# Carregar .env se existir
if [ -f .env ]; then
    export $(grep -v '^#' .env | xargs)
fi

echo "🔐 Criando usuários MQTT para o Infra Tamagotchi..."
echo ""

# Remove arquivo antigo e cria vazio
rm -f "$PASSWD_FILE"
touch "$PASSWD_FILE"

# Criar primeiro usuário (flag -c cria/sobrescreve o arquivo)
echo "→ Usuário: cardputer (dispositivo M5Stack)"
docker run --rm -v "$(pwd)/config:/mosquitto/config" eclipse-mosquitto:2.0 \
    mosquitto_passwd -b -c /mosquitto/config/passwd cardputer "${MQTT_CARDPUTER_PASS:-cardputer123}"

# Adicionar demais usuários (sem -c para não sobrescrever)
echo "→ Usuário: n8n (publisher de eventos)"
docker run --rm -v "$(pwd)/config:/mosquitto/config" eclipse-mosquitto:2.0 \
    mosquitto_passwd -b /mosquitto/config/passwd n8n "${MQTT_N8N_PASS:-n8n123}"

echo "→ Usuário: admin (acesso total)"
docker run --rm -v "$(pwd)/config:/mosquitto/config" eclipse-mosquitto:2.0 \
    mosquitto_passwd -b /mosquitto/config/passwd admin "${MQTT_ADMIN_PASS:-admin123}"

echo ""
echo "✅ Arquivo de senhas criado em: $PASSWD_FILE"
echo ""
echo "⚠️  IMPORTANTE: Altere as senhas padrão!"
echo "   Defina as variáveis de ambiente antes de rodar:"
echo ""
echo "   export MQTT_CARDPUTER_PASS=sua_senha_cardputer"
echo "   export MQTT_N8N_PASS=sua_senha_n8n"
echo "   export MQTT_ADMIN_PASS=sua_senha_admin"
echo ""
echo "🚀 Agora rode: docker compose up -d"
