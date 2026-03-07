#pragma once

#include <Arduino.h>
#include <M5Unified.h>
#include "ui/Animations.h"

enum class ScreenId {
    MAIN,
    METRICS,
    HISTORY,
    DETAIL,
    OFFLINE,
};

class ScreenManager {
public:
    void begin();
    void loop();
    void switchTo(ScreenId screen);
    ScreenId current() const;
    Animations& animations();

private:
    void renderMain();
    void renderMetrics();
    void renderHistory();
    void renderDetail();
    void renderOffline();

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

    friend class MainScreen;
};
