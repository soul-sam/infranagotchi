#pragma once

#include <Arduino.h>
#include <M5Unified.h>
#include "ui/Animations.h"

class VoiceChatManager;

enum class ScreenId {
    MAIN,
    METRICS,
    HISTORY,
    DETAIL,
    CHAT,
    OFFLINE,
};

class ScreenManager {
public:
    void begin();
    void loop();
    void switchTo(ScreenId screen);
    ScreenId current() const;
    Animations& animations();
    void setVoiceChatManager(VoiceChatManager* vcm);

private:
    void renderMain();
    void renderMetrics();
    void renderHistory();
    void renderDetail();
    void renderOffline();
    void renderChat();

    // Drawing helpers
    void drawHeader();
    void drawFooter();
    void drawFace(int centerX, int centerY);
    void drawServiceList(int startY);
    void drawProgressBar(int x, int y, int w, int h, float value, uint16_t color);
    void drawLastEvent(int y);

    ScreenId _current = ScreenId::MAIN;
    Animations _animations;
    M5Canvas* _canvas = nullptr;
    unsigned long _lastRender = 0;
    int _historyScroll = 0;
    int _detailIndex = 0;

    VoiceChatManager* _voiceChat = nullptr;

    friend class MainScreen;
};
