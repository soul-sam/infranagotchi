#pragma once

#include <Arduino.h>
#include <M5Unified.h>

class VoiceRecorder {
public:
    void begin();
    void startRecording();
    void stopRecording();
    bool isRecording() const;
    bool recordChunk();  // Read one chunk from mic, returns true if samples were added

    const int16_t* getBuffer() const;
    size_t getSampleCount() const;
    uint32_t getSampleRate() const;

    // Build a WAV file in memory from the recorded buffer
    size_t buildWav(uint8_t* outBuf, size_t outBufSize) const;

private:
    static constexpr uint32_t SAMPLE_RATE = 16000;
    static constexpr size_t MAX_RECORD_SECONDS = 10;
    static constexpr size_t BUFFER_SAMPLES = SAMPLE_RATE * MAX_RECORD_SECONDS;
    static constexpr size_t CHUNK_SAMPLES = 320;  // 20ms at 16kHz

    int16_t* _buffer = nullptr;
    size_t _sampleCount = 0;
    bool _recording = false;

    void writeWavHeader(uint8_t* buf, uint32_t dataSize) const;
};
