#include "ui/ScreenManager.h"
#include "core/AppState.h"
#include "core/Config.h"
#include "core/EventBus.h"
#include "domain/TamagotchiState.h"
#include "audio/VoiceChatManager.h"
#include <WiFi.h>

// ─── Color Palette ──────────────────────────────────────
#define CLR_BG        M5.Display.color565(12, 12, 20)
#define CLR_PANEL     M5.Display.color565(20, 22, 35)
#define CLR_HEADER    M5.Display.color565(25, 28, 45)
#define CLR_TEXT      M5.Display.color565(200, 205, 220)
#define CLR_DIM       M5.Display.color565(80, 85, 100)
#define CLR_GREEN     M5.Display.color565(80, 200, 80)
#define CLR_YELLOW    M5.Display.color565(230, 200, 50)
#define CLR_RED       M5.Display.color565(230, 60, 60)
#define CLR_CYAN      M5.Display.color565(60, 200, 230)
#define CLR_ACCENT    M5.Display.color565(100, 140, 255)
#define CLR_BAR_BG    M5.Display.color565(35, 38, 55)

void ScreenManager::begin() {
    _canvas = new M5Canvas(&M5.Display);
    _canvas->createSprite(Config::SCREEN_WIDTH, Config::SCREEN_HEIGHT);
    _canvas->setTextDatum(TL_DATUM);
    _animations.begin();
    _lastRender = millis();
}

void ScreenManager::loop() {
    unsigned long now = millis();
    if (now - _lastRender < Config::SCREEN_REFRESH_MS) return;
    _lastRender = now;

    AppState& state = AppState::instance();
    _animations.setMood(state.mood);
    _animations.update();

    // Auto-switch to offline screen
    if (state.mood == TamagotchiMood::OFFLINE && _current != ScreenId::OFFLINE) {
        _current = ScreenId::OFFLINE;
    }
    if (state.mood != TamagotchiMood::OFFLINE && _current == ScreenId::OFFLINE) {
        _current = ScreenId::MAIN;
    }

    _canvas->fillSprite(CLR_BG);

    switch (_current) {
        case ScreenId::MAIN:    renderMain();    break;
        case ScreenId::METRICS: renderMetrics(); break;
        case ScreenId::HISTORY: renderHistory(); break;
        case ScreenId::DETAIL:  renderDetail();  break;
        case ScreenId::CHAT:    renderChat();    break;
        case ScreenId::OFFLINE: renderOffline(); break;
    }

    _canvas->pushSprite(0, 0);
}

void ScreenManager::switchTo(ScreenId screen) {
    _current = screen;
    _historyScroll = 0;
    _detailIndex = 0;
    AppState::instance().currentScreen = [screen]() -> String {
        switch (screen) {
            case ScreenId::MAIN:    return "main";
            case ScreenId::METRICS: return "metrics";
            case ScreenId::HISTORY: return "history";
            case ScreenId::DETAIL:  return "detail";
            case ScreenId::CHAT:    return "chat";
            case ScreenId::OFFLINE: return "offline";
            default: return "main";
        }
    }();
}

ScreenId ScreenManager::current() const {
    return _current;
}

Animations& ScreenManager::animations() {
    return _animations;
}

// ═══════════════════════════════════════════════════════
// MAIN SCREEN
// ═══════════════════════════════════════════════════════
void ScreenManager::renderMain() {
    drawHeader();

    AppState& state = AppState::instance();
    int breathY = _animations.getBreathOffset();
    int bounceY = _animations.getBounceOffset();
    int shakeX  = _animations.getShakeOffset();

    // ─── Tamagotchi face ────────────────────────────────
    int faceX = 60 + shakeX;
    int faceY = 42 + breathY + bounceY;
    drawFace(faceX, faceY);

    // ─── Service list (right side) ─────────────────────
    drawServiceList(18);

    // ─── Last event bar ────────────────────────────────
    drawLastEvent(95);

    // ─── Footer ────────────────────────────────────────
    drawFooter();
}

// ═══════════════════════════════════════════════════════
// METRICS SCREEN
// ═══════════════════════════════════════════════════════
void ScreenManager::renderMetrics() {
    AppState& state = AppState::instance();

    // Title bar
    _canvas->fillRect(0, 0, Config::SCREEN_WIDTH, 16, CLR_HEADER);
    _canvas->setTextColor(CLR_ACCENT);
    _canvas->setTextSize(1);
    _canvas->drawString("METRICS", 4, 4);

    if (!state.hasMetrics) {
        _canvas->setTextColor(CLR_DIM);
        _canvas->drawString("Waiting for metrics data...", 10, 50);
        drawFooter();
        return;
    }

    InfraMetrics& m = state.latestMetrics;
    int y = 22;
    int barW = 140;
    int barH = 8;
    int labelX = 4;
    int barX = 55;
    int valX = 200;

    // CPU
    _canvas->setTextColor(CLR_TEXT);
    _canvas->drawString("CPU", labelX, y);
    uint16_t cpuClr = m.cpu > 90 ? CLR_RED : (m.cpu > 70 ? CLR_YELLOW : CLR_GREEN);
    drawProgressBar(barX, y + 1, barW, barH, m.cpu / 100.0f, cpuClr);
    _canvas->setTextColor(cpuClr);
    _canvas->drawString(String((int)m.cpu) + "%", valX, y);
    y += 18;

    // RAM
    _canvas->setTextColor(CLR_TEXT);
    _canvas->drawString("RAM", labelX, y);
    uint16_t ramClr = m.ram > 90 ? CLR_RED : (m.ram > 75 ? CLR_YELLOW : CLR_GREEN);
    drawProgressBar(barX, y + 1, barW, barH, m.ram / 100.0f, ramClr);
    _canvas->setTextColor(ramClr);
    _canvas->drawString(String((int)m.ram) + "%", valX, y);
    y += 18;

    // DISK
    _canvas->setTextColor(CLR_TEXT);
    _canvas->drawString("DISK", labelX, y);
    uint16_t diskClr = m.disk > 90 ? CLR_RED : (m.disk > 80 ? CLR_YELLOW : CLR_GREEN);
    drawProgressBar(barX, y + 1, barW, barH, m.disk / 100.0f, diskClr);
    _canvas->setTextColor(diskClr);
    _canvas->drawString(String((int)m.disk) + "%", valX, y);
    y += 18;

    // NET
    _canvas->setTextColor(CLR_TEXT);
    _canvas->drawString("NET", labelX, y);
    _canvas->setTextColor(CLR_CYAN);
    _canvas->drawString(m.net, barX, y);
    y += 18;

    // Timestamp
    _canvas->setTextColor(CLR_DIM);
    _canvas->drawString("Updated: " + m.timestamp.substring(11, 19), 4, y + 4);

    drawFooter();
}

// ═══════════════════════════════════════════════════════
// HISTORY SCREEN
// ═══════════════════════════════════════════════════════
void ScreenManager::renderHistory() {
    AppState& state = AppState::instance();

    _canvas->fillRect(0, 0, Config::SCREEN_WIDTH, 16, CLR_HEADER);
    _canvas->setTextColor(CLR_ACCENT);
    _canvas->setTextSize(1);
    _canvas->drawString("INCIDENT HISTORY", 4, 4);

    size_t count = state.incidents.count();
    if (count == 0) {
        _canvas->setTextColor(CLR_DIM);
        _canvas->drawString("No incidents recorded", 10, 50);
        drawFooter();
        return;
    }

    _canvas->setTextColor(CLR_TEXT);
    _canvas->drawString(String(count) + " incidents", 170, 4);

    int y = 20;
    int maxVisible = 6;
    int startIdx = _historyScroll;
    int endIdx = min((int)count, startIdx + maxVisible);

    for (int i = startIdx; i < endIdx; i++) {
        const Incident& inc = state.incidents.get(i);

        // Color indicator
        uint16_t clr = serviceLevelToColor(inc.level);
        _canvas->fillRect(2, y, 3, 14, clr);

        // Type icon
        _canvas->setTextColor(clr);
        _canvas->drawString(inc.type == "recovery" ? "+" : "!", 8, y + 2);

        // Title (truncated)
        _canvas->setTextColor(CLR_TEXT);
        String title = inc.title;
        if (title.length() > 22) title = title.substring(0, 22) + "..";
        _canvas->drawString(title, 18, y + 2);

        // Time
        _canvas->setTextColor(CLR_DIM);
        String time = inc.timestamp.length() >= 16 ? inc.timestamp.substring(11, 16) : "??:??";
        _canvas->drawString(time, 205, y + 2);

        y += 16;
    }

    // Scroll indicator
    if (count > (size_t)maxVisible) {
        _canvas->setTextColor(CLR_DIM);
        if (_historyScroll > 0) _canvas->drawString("^ UP", 100, 18);
        if (endIdx < (int)count) _canvas->drawString("v DOWN", 95, 118);
    }

    drawFooter();
}

// ═══════════════════════════════════════════════════════
// DETAIL SCREEN
// ═══════════════════════════════════════════════════════
void ScreenManager::renderDetail() {
    AppState& state = AppState::instance();

    _canvas->fillRect(0, 0, Config::SCREEN_WIDTH, 16, CLR_HEADER);
    _canvas->setTextColor(CLR_ACCENT);
    _canvas->setTextSize(1);
    _canvas->drawString("INCIDENT DETAIL", 4, 4);

    if (state.incidents.isEmpty()) {
        _canvas->setTextColor(CLR_DIM);
        _canvas->drawString("No incident selected", 10, 50);
        drawFooter();
        return;
    }

    const Incident& inc = state.incidents.get(_detailIndex);
    uint16_t clr = serviceLevelToColor(inc.level);

    int y = 22;

    // Type + Level badge
    _canvas->fillRoundRect(4, y, 60, 14, 3, clr);
    _canvas->setTextColor(CLR_BG);
    _canvas->drawString(inc.type == "recovery" ? "RECOVERY" : serviceLevelToLabel(inc.level), 8, y + 3);

    _canvas->setTextColor(CLR_TEXT);
    _canvas->drawString(inc.service, 70, y + 3);
    y += 20;

    // Title
    _canvas->setTextColor(CLR_TEXT);
    _canvas->drawString(inc.title, 4, y);
    y += 14;

    // Message (word-wrapped, 2 lines max)
    _canvas->setTextColor(CLR_DIM);
    String msg = inc.message;
    if (msg.length() > 40) {
        _canvas->drawString(msg.substring(0, 40), 4, y);
        y += 12;
        if (msg.length() > 80) msg = msg.substring(40, 80) + "..";
        else msg = msg.substring(40);
        _canvas->drawString(msg, 4, y);
    } else {
        _canvas->drawString(msg, 4, y);
    }
    y += 16;

    // Timestamp
    _canvas->setTextColor(CLR_ACCENT);
    _canvas->drawString("Time: " + inc.timestamp, 4, y);
    y += 14;

    // Navigation hint
    _canvas->setTextColor(CLR_DIM);
    _canvas->drawString(String(_detailIndex + 1) + "/" + String(state.incidents.count()), 4, y);

    drawFooter();
}

// ═══════════════════════════════════════════════════════
// OFFLINE SCREEN
// ═══════════════════════════════════════════════════════
void ScreenManager::renderOffline() {
    AppState& state = AppState::instance();

    int breathY = _animations.getBreathOffset();

    // Sleeping face
    _canvas->setTextColor(CLR_DIM);
    _canvas->setTextSize(2);
    _canvas->setTextDatum(MC_DATUM);
    _canvas->drawString("(-_-) zzZ", Config::SCREEN_WIDTH / 2, 40 + breathY);
    _canvas->setTextDatum(TL_DATUM);
    _canvas->setTextSize(1);

    // Status
    _canvas->setTextColor(CLR_DIM);
    _canvas->drawString("OFFLINE", 95, 65);

    int y = 80;
    _canvas->setTextColor(CLR_TEXT);
    _canvas->drawString("WiFi: ", 60, y);
    _canvas->setTextColor(state.wifiConnected ? CLR_GREEN : CLR_RED);
    _canvas->drawString(state.wifiConnected ? "OK" : "DOWN", 100, y);

    y += 14;
    _canvas->setTextColor(CLR_TEXT);
    _canvas->drawString("MQTT: ", 60, y);
    _canvas->setTextColor(state.mqttConnected ? CLR_GREEN : CLR_RED);
    _canvas->drawString(state.mqttConnected ? "OK" : "DOWN", 100, y);

    y += 14;
    _canvas->setTextColor(CLR_DIM);
    _canvas->drawString("Press R to reconnect", 55, y);

    drawFooter();
}

// ═══════════════════════════════════════════════════════
// DRAWING HELPERS
// ═══════════════════════════════════════════════════════

void ScreenManager::drawHeader() {
    AppState& state = AppState::instance();

    _canvas->fillRect(0, 0, Config::SCREEN_WIDTH, 14, CLR_HEADER);
    _canvas->setTextSize(1);

    // Title
    _canvas->setTextColor(moodToColor(state.mood));
    _canvas->drawString("INFRA TAMAGOTCHI", 4, 3);

    // Mood label
    _canvas->setTextColor(CLR_DIM);
    _canvas->drawString(moodToLabel(state.mood), 160, 3);

    // Mute indicator
    if (state.muted) {
        _canvas->setTextColor(CLR_RED);
        _canvas->drawString("M", 230, 3);
    }
}

void ScreenManager::drawFooter() {
    AppState& state = AppState::instance();
    int y = Config::SCREEN_HEIGHT - 12;

    _canvas->fillRect(0, y, Config::SCREEN_WIDTH, 12, CLR_HEADER);

    // MQTT status
    uint16_t mqttClr = state.mqttConnected ? CLR_GREEN : CLR_RED;
    _canvas->fillCircle(8, y + 6, 3, mqttClr);
    _canvas->setTextColor(CLR_DIM);
    _canvas->setTextSize(1);
    _canvas->drawString(state.mqttConnected ? "MQTT" : "DISC", 14, y + 2);

    // WiFi RSSI
    if (state.wifiConnected) {
        _canvas->setTextColor(CLR_DIM);
        int rssi = WiFi.RSSI();
        _canvas->drawString(String(rssi) + "dBm", 50, y + 2);
    }

    // Uptime
    unsigned long up = state.uptime;
    char uptimeStr[16];
    snprintf(uptimeStr, sizeof(uptimeStr), "%02lu:%02lu:%02lu", up / 3600, (up % 3600) / 60, up % 60);
    _canvas->setTextColor(CLR_DIM);
    _canvas->drawString(uptimeStr, 100, y + 2);

    // Key hints
    _canvas->setTextColor(CLR_ACCENT);
    switch (_current) {
        case ScreenId::MAIN:
            _canvas->drawString("H:Hist M:Metr V:Chat", 150, y + 2);
            break;
        case ScreenId::METRICS:
            _canvas->drawString("I:Main H:Hist", 165, y + 2);
            break;
        case ScreenId::HISTORY:
            _canvas->drawString("I:Main D:Detail", 158, y + 2);
            break;
        case ScreenId::DETAIL:
            _canvas->drawString("I:Main </>:Nav", 160, y + 2);
            break;
        case ScreenId::CHAT:
            _canvas->drawString("V:Falar I:Main", 158, y + 2);
            break;
        case ScreenId::OFFLINE:
            _canvas->drawString("R:Reconnect", 170, y + 2);
            break;
    }
}

void ScreenManager::setVoiceChatManager(VoiceChatManager* vcm) {
    _voiceChat = vcm;
}

// ═══════════════════════════════════════════════════════
// CHAT SCREEN
// ═══════════════════════════════════════════════════════
void ScreenManager::renderChat() {
    // Title bar
    _canvas->fillRect(0, 0, Config::SCREEN_WIDTH, 16, CLR_HEADER);
    _canvas->setTextColor(CLR_ACCENT);
    _canvas->setTextSize(1);
    _canvas->drawString("SAMAEL", 4, 4);

    if (!_voiceChat) {
        _canvas->setTextColor(CLR_DIM);
        _canvas->drawString("Voice chat not available", 10, 50);
        drawFooter();
        return;
    }

    VoiceChatState vstate = _voiceChat->getState();

    // Status indicator (right side of header)
    switch (vstate) {
        case VoiceChatState::RECORDING:
            _canvas->setTextColor(CLR_RED);
            _canvas->drawString("[REC]", 195, 4);
            break;
        case VoiceChatState::SENDING:
            _canvas->setTextColor(CLR_YELLOW);
            _canvas->drawString("[...]", 195, 4);
            break;
        default:
            _canvas->setTextColor(CLR_GREEN);
            _canvas->drawString("[OK]", 200, 4);
            break;
    }

    // Chat history area
    int y = 18;
    int maxY = Config::SCREEN_HEIGHT - 26;
    size_t count = _voiceChat->getChatCount();
    const ChatMessage* history = _voiceChat->getChatHistory();

    // Calculate visible messages from bottom up
    if (count > 0) {
        // Show messages starting from oldest visible
        int lineHeight = 14;
        int maxLines = (maxY - y) / lineHeight;
        size_t startIdx = count > (size_t)maxLines ? count - maxLines : 0;

        for (size_t i = startIdx; i < count; i++) {
            size_t ringIdx = (i) % VoiceChatManager::MAX_CHAT_HISTORY;
            const ChatMessage& msg = history[ringIdx];

            if (y >= maxY) break;

            if (msg.isUser) {
                // User message — right aligned, dimmer
                _canvas->setTextColor(CLR_CYAN);
                _canvas->drawString("> ", 4, y);
                String txt = msg.text;
                if (txt.length() > 35) txt = txt.substring(0, 35) + "..";
                _canvas->setTextColor(CLR_DIM);
                _canvas->drawString(txt, 16, y);
            } else {
                // AI response — left aligned, bright, with face icon
                _canvas->setTextColor(CLR_GREEN);
                _canvas->drawString("$ ", 4, y);

                // Word wrap for AI response (up to 2 lines)
                String txt = msg.text;
                _canvas->setTextColor(CLR_TEXT);
                if (txt.length() > 35) {
                    _canvas->drawString(txt.substring(0, 35), 16, y);
                    y += lineHeight;
                    if (y < maxY) {
                        String rest = txt.substring(35);
                        if (rest.length() > 35) rest = rest.substring(0, 35) + "..";
                        _canvas->drawString(rest, 16, y);
                    }
                } else {
                    _canvas->drawString(txt, 16, y);
                }
            }

            y += lineHeight;
        }
    }

    // Status bar (above footer)
    int statusY = Config::SCREEN_HEIGHT - 24;
    _canvas->fillRect(0, statusY, Config::SCREEN_WIDTH, 12, CLR_PANEL);

    if (vstate == VoiceChatState::RECORDING) {
        // Recording animation — pulsing dot
        unsigned long pulse = (millis() / 300) % 2;
        _canvas->setTextColor(pulse ? CLR_RED : CLR_BG);
        _canvas->fillCircle(8, statusY + 6, 3, pulse ? CLR_RED : CLR_DIM);
        _canvas->setTextColor(CLR_RED);
        _canvas->drawString("Gravando...", 16, statusY + 2);
    } else {
        _canvas->setTextColor(CLR_DIM);
        _canvas->drawString(_voiceChat->getStatusText(), 4, statusY + 2);
    }

    drawFooter();
}

void ScreenManager::drawFace(int centerX, int centerY) {
    AppState& state = AppState::instance();
    uint16_t faceColor = moodToColor(state.mood);

    // Flash effect for critical
    if (_animations.isFlashing()) {
        _canvas->fillRect(0, 14, Config::SCREEN_WIDTH, 80, CLR_RED);
    }

    // Draw face text
    _canvas->setTextColor(faceColor);
    _canvas->setTextSize(2);
    _canvas->setTextDatum(MC_DATUM);

    const char* face = moodToFace(state.mood);

    // Blink effect: replace eyes with dashes
    if (_animations.isBlinking() && _animations.getBlinkPhase() > 0.4f) {
        // Show closed-eye variant
        switch (state.mood) {
            case TamagotchiMood::HEALTHY:    face = "(-_-)"; break;
            case TamagotchiMood::WARNING:    face = "(-_-)"; break;
            case TamagotchiMood::RECOVERING: face = "(-_-)'"; break;
            default: break;
        }
    }

    _canvas->drawString(face, centerX, centerY);
    _canvas->setTextDatum(TL_DATUM);
    _canvas->setTextSize(1);

    // Sparkle effect (recovery)
    if (_animations.getSparklePhase() > 0.0f) {
        float phase = _animations.getSparklePhase();
        int sparkleY = centerY - 20 - (int)(phase * 15);
        _canvas->setTextColor(CLR_CYAN);
        _canvas->drawString("*", centerX - 15, sparkleY);
        _canvas->drawString("*", centerX + 15, sparkleY - 5);
        _canvas->drawString("*", centerX, sparkleY - 10);
    }
}

void ScreenManager::drawServiceList(int startY) {
    AppState& state = AppState::instance();

    int x = 130;
    int y = startY;

    _canvas->setTextSize(1);

    for (size_t i = 0; i < state.serviceCount && i < 6; i++) {
        const ServiceStatus& svc = state.services[i];

        // Service name (truncated to 8 chars)
        _canvas->setTextColor(CLR_TEXT);
        String name = svc.name;
        name.toUpperCase();
        if (name.length() > 8) name = name.substring(0, 8);
        _canvas->drawString(name, x, y);

        // Status label
        uint16_t clr = serviceLevelToColor(svc.level);
        _canvas->setTextColor(clr);
        _canvas->drawString(serviceLevelToLabel(svc.level), x + 65, y);

        y += 12;
    }

    if (state.serviceCount == 0) {
        _canvas->setTextColor(CLR_DIM);
        _canvas->drawString("No services", x, y);
    }
}

void ScreenManager::drawProgressBar(int x, int y, int w, int h, float value, uint16_t color) {
    value = constrain(value, 0.0f, 1.0f);
    _canvas->fillRoundRect(x, y, w, h, 2, CLR_BAR_BG);
    int fillW = (int)(value * (w - 2));
    if (fillW > 0) {
        _canvas->fillRoundRect(x + 1, y + 1, fillW, h - 2, 1, color);
    }
}

void ScreenManager::drawLastEvent(int y) {
    AppState& state = AppState::instance();

    if (state.lastEventTitle.length() == 0) return;

    _canvas->fillRoundRect(2, y, Config::SCREEN_WIDTH - 4, 22, 3, CLR_PANEL);

    _canvas->setTextColor(CLR_DIM);
    _canvas->setTextSize(1);
    _canvas->drawString("LAST EVENT", 6, y + 2);

    _canvas->setTextColor(CLR_TEXT);
    String title = state.lastEventTitle;
    if (title.length() > 25) title = title.substring(0, 25) + "..";
    _canvas->drawString(title, 6, y + 12);

    _canvas->setTextColor(CLR_ACCENT);
    _canvas->drawString(state.lastEventTime, 200, y + 12);
}
