#pragma once

#include <Arduino.h>
#include <M5Unified.h>
#include "domain/TamagotchiState.h"

class Animations {
public:
    void begin();
    void update();

    // Get current animation offsets for rendering
    int getBreathOffset() const;
    int getBounceOffset() const;
    float getBlinkPhase() const;       // 0.0 = open, 1.0 = closed
    bool isBlinking() const;
    int getShakeOffset() const;
    bool isFlashing() const;
    float getSparklePhase() const;

    // Trigger one-shot animations
    void triggerBlink();
    void triggerWarningShake();
    void triggerCriticalFlash();
    void triggerRecoverySparkle();

    // Set mood for idle animation selection
    void setMood(TamagotchiMood mood);

private:
    TamagotchiMood _mood = TamagotchiMood::HEALTHY;
    unsigned long _lastFrame = 0;
    unsigned long _animTime = 0;

    // Breathing
    float _breathAngle = 0.0f;

    // Blinking
    bool _blinking = false;
    unsigned long _blinkStart = 0;
    unsigned long _nextBlink = 0;
    static constexpr unsigned long BLINK_DURATION = 150;

    // Bounce
    float _bounceAngle = 0.0f;

    // Warning shake
    bool _shaking = false;
    unsigned long _shakeStart = 0;
    static constexpr unsigned long SHAKE_DURATION = 500;

    // Critical flash
    bool _flashing = false;
    unsigned long _flashStart = 0;
    static constexpr unsigned long FLASH_DURATION = 2000;

    // Recovery sparkle
    bool _sparkling = false;
    unsigned long _sparkleStart = 0;
    static constexpr unsigned long SPARKLE_DURATION = 1500;
};
