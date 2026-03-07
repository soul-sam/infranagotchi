#pragma once

#include <Arduino.h>

class SoundManager {
public:
    void begin();
    void loop();

    void playWarningBeep();
    void playCriticalAlarm();
    void playRecoveryChime();
    void playConnectedBeep();
    void playKeyClick();

    void setMuted(bool muted);
    bool isMuted() const;
    void toggleMute();

private:
    void tone(uint16_t freq, uint16_t durationMs);
    void noTone();

    bool _muted = false;

    // Alarm sequencer
    struct ToneStep {
        uint16_t freq;
        uint16_t durationMs;
        uint16_t pauseMs;
    };

    static constexpr size_t MAX_STEPS = 8;
    ToneStep _sequence[MAX_STEPS];
    size_t _seqLength = 0;
    size_t _seqIndex = 0;
    bool _playing = false;
    unsigned long _stepStart = 0;
    bool _inPause = false;
};
