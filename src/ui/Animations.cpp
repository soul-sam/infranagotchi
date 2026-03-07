#include "ui/Animations.h"
#include "core/Config.h"
#include <math.h>

void Animations::begin() {
    _lastFrame = millis();
    _nextBlink = millis() + random(2000, 5000);
}

void Animations::update() {
    unsigned long now = millis();
    unsigned long dt = now - _lastFrame;
    _lastFrame = now;
    _animTime += dt;

    // ─── Breathing (sinusoidal, always active) ──────────
    _breathAngle += (dt / 1000.0f) * 2.0f;
    if (_breathAngle > 6.2832f) _breathAngle -= 6.2832f;

    // ─── Bounce (for healthy mood) ──────────────────────
    if (_mood == TamagotchiMood::HEALTHY || _mood == TamagotchiMood::RECOVERING) {
        _bounceAngle += (dt / 1000.0f) * 3.0f;
        if (_bounceAngle > 6.2832f) _bounceAngle -= 6.2832f;
    }

    // ─── Auto-blink ────────────────────────────────────
    if (!_blinking && now >= _nextBlink && _mood != TamagotchiMood::OFFLINE) {
        triggerBlink();
    }
    if (_blinking && now - _blinkStart > BLINK_DURATION) {
        _blinking = false;
        _nextBlink = now + random(3000, 7000);
    }

    // ─── Shake decay ───────────────────────────────────
    if (_shaking && now - _shakeStart > SHAKE_DURATION) {
        _shaking = false;
    }

    // ─── Flash decay ───────────────────────────────────
    if (_flashing && now - _flashStart > FLASH_DURATION) {
        _flashing = false;
    }

    // ─── Sparkle decay ─────────────────────────────────
    if (_sparkling && now - _sparkleStart > SPARKLE_DURATION) {
        _sparkling = false;
    }
}

int Animations::getBreathOffset() const {
    return (int)(sinf(_breathAngle) * 2.0f);
}

int Animations::getBounceOffset() const {
    if (_mood != TamagotchiMood::HEALTHY && _mood != TamagotchiMood::RECOVERING) return 0;
    return (int)(sinf(_bounceAngle) * 1.5f);
}

float Animations::getBlinkPhase() const {
    if (!_blinking) return 0.0f;
    unsigned long elapsed = millis() - _blinkStart;
    float t = (float)elapsed / BLINK_DURATION;
    // Triangle wave: 0 → 1 → 0
    return (t < 0.5f) ? (t * 2.0f) : (2.0f - t * 2.0f);
}

bool Animations::isBlinking() const {
    return _blinking;
}

int Animations::getShakeOffset() const {
    if (!_shaking) return 0;
    unsigned long elapsed = millis() - _shakeStart;
    float decay = 1.0f - (float)elapsed / SHAKE_DURATION;
    return (int)(sinf(elapsed * 0.03f) * 4.0f * decay);
}

bool Animations::isFlashing() const {
    if (!_flashing) return false;
    unsigned long elapsed = millis() - _flashStart;
    return (elapsed / 200) % 2 == 0;
}

float Animations::getSparklePhase() const {
    if (!_sparkling) return 0.0f;
    unsigned long elapsed = millis() - _sparkleStart;
    return (float)elapsed / SPARKLE_DURATION;
}

void Animations::triggerBlink() {
    _blinking = true;
    _blinkStart = millis();
}

void Animations::triggerWarningShake() {
    _shaking = true;
    _shakeStart = millis();
}

void Animations::triggerCriticalFlash() {
    _flashing = true;
    _flashStart = millis();
}

void Animations::triggerRecoverySparkle() {
    _sparkling = true;
    _sparkleStart = millis();
}

void Animations::setMood(TamagotchiMood mood) {
    _mood = mood;
}
