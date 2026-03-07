#include "audio/SoundManager.h"
#include <M5Unified.h>

void SoundManager::begin() {
    M5.Speaker.begin();
    M5.Speaker.setVolume(128);
    _muted = false;
    _playing = false;
}

void SoundManager::loop() {
    if (!_playing || _muted) return;

    unsigned long now = millis();
    unsigned long elapsed = now - _stepStart;

    if (_inPause) {
        if (elapsed >= _sequence[_seqIndex].pauseMs) {
            _seqIndex++;
            if (_seqIndex >= _seqLength) {
                _playing = false;
                return;
            }
            _inPause = false;
            _stepStart = now;
            tone(_sequence[_seqIndex].freq, _sequence[_seqIndex].durationMs);
        }
    } else {
        if (elapsed >= _sequence[_seqIndex].durationMs) {
            noTone();
            if (_sequence[_seqIndex].pauseMs > 0) {
                _inPause = true;
                _stepStart = now;
            } else {
                _seqIndex++;
                if (_seqIndex >= _seqLength) {
                    _playing = false;
                    return;
                }
                _stepStart = now;
                tone(_sequence[_seqIndex].freq, _sequence[_seqIndex].durationMs);
            }
        }
    }
}

void SoundManager::playWarningBeep() {
    if (_muted) return;
    _seqLength = 2;
    _sequence[0] = {880, 80, 60};
    _sequence[1] = {660, 80, 0};
    _seqIndex = 0;
    _playing = true;
    _inPause = false;
    _stepStart = millis();
    tone(_sequence[0].freq, _sequence[0].durationMs);
}

void SoundManager::playCriticalAlarm() {
    if (_muted) return;
    _seqLength = 6;
    _sequence[0] = {1000, 100, 50};
    _sequence[1] = {800,  100, 50};
    _sequence[2] = {1000, 100, 50};
    _sequence[3] = {800,  100, 50};
    _sequence[4] = {1000, 100, 50};
    _sequence[5] = {800,  100, 0};
    _seqIndex = 0;
    _playing = true;
    _inPause = false;
    _stepStart = millis();
    tone(_sequence[0].freq, _sequence[0].durationMs);
}

void SoundManager::playRecoveryChime() {
    if (_muted) return;
    _seqLength = 3;
    _sequence[0] = {523, 100, 30};
    _sequence[1] = {659, 100, 30};
    _sequence[2] = {784, 200, 0};
    _seqIndex = 0;
    _playing = true;
    _inPause = false;
    _stepStart = millis();
    tone(_sequence[0].freq, _sequence[0].durationMs);
}

void SoundManager::playConnectedBeep() {
    if (_muted) return;
    _seqLength = 2;
    _sequence[0] = {440, 60, 30};
    _sequence[1] = {880, 100, 0};
    _seqIndex = 0;
    _playing = true;
    _inPause = false;
    _stepStart = millis();
    tone(_sequence[0].freq, _sequence[0].durationMs);
}

void SoundManager::playKeyClick() {
    if (_muted) return;
    _seqLength = 1;
    _sequence[0] = {1200, 15, 0};
    _seqIndex = 0;
    _playing = true;
    _inPause = false;
    _stepStart = millis();
    tone(_sequence[0].freq, _sequence[0].durationMs);
}

void SoundManager::setMuted(bool muted) {
    _muted = muted;
    if (_muted) {
        noTone();
        _playing = false;
    }
}

bool SoundManager::isMuted() const {
    return _muted;
}

void SoundManager::toggleMute() {
    setMuted(!_muted);
}

void SoundManager::tone(uint16_t freq, uint16_t durationMs) {
    M5.Speaker.tone(freq, durationMs);
}

void SoundManager::noTone() {
    M5.Speaker.stop();
}
