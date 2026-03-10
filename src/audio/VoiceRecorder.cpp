#include "audio/VoiceRecorder.h"

void VoiceRecorder::begin() {
    // Allocate recording buffer in PSRAM (ESP32-S3 has PSRAM)
    _buffer = (int16_t*)ps_malloc(BUFFER_SAMPLES * sizeof(int16_t));
    if (!_buffer) {
        Serial.println("[VOICE] Failed to allocate recording buffer!");
        _buffer = (int16_t*)malloc(SAMPLE_RATE * 3 * sizeof(int16_t)); // Fallback: 3s
    }
    _sampleCount = 0;
    _recording = false;

    // Configure microphone
    auto mic_cfg = M5.Mic.config();
    mic_cfg.sample_rate = SAMPLE_RATE;
    mic_cfg.magnification = 16;
    mic_cfg.over_sampling = 2;
    mic_cfg.noise_filter_level = 8;
    M5.Mic.config(mic_cfg);

    Serial.printf("[VOICE] Recorder ready. Buffer: %u samples (%u sec)\n",
                  BUFFER_SAMPLES, MAX_RECORD_SECONDS);
}

void VoiceRecorder::startRecording() {
    if (_recording) return;

    _sampleCount = 0;
    memset(_buffer, 0, BUFFER_SAMPLES * sizeof(int16_t));

    M5.Mic.begin();
    _recording = true;

    Serial.println("[VOICE] Recording started");
}

bool VoiceRecorder::recordChunk() {
    if (!_recording || _sampleCount >= BUFFER_SAMPLES) return false;

    int16_t chunk[CHUNK_SAMPLES];
    if (M5.Mic.record(chunk, CHUNK_SAMPLES, SAMPLE_RATE)) {
        size_t toCopy = min((size_t)CHUNK_SAMPLES, BUFFER_SAMPLES - _sampleCount);
        memcpy(_buffer + _sampleCount, chunk, toCopy * sizeof(int16_t));
        _sampleCount += toCopy;
        return true;
    }
    return false;
}

void VoiceRecorder::stopRecording() {
    if (!_recording) return;

    // Grab one last chunk
    recordChunk();

    M5.Mic.end();
    _recording = false;

    Serial.printf("[VOICE] Recording stopped. %u samples (%.1f sec)\n",
                  _sampleCount, (float)_sampleCount / SAMPLE_RATE);
}

bool VoiceRecorder::isRecording() const {
    return _recording;
}

const int16_t* VoiceRecorder::getBuffer() const {
    return _buffer;
}

size_t VoiceRecorder::getSampleCount() const {
    return _sampleCount;
}

uint32_t VoiceRecorder::getSampleRate() const {
    return SAMPLE_RATE;
}

void VoiceRecorder::writeWavHeader(uint8_t* buf, uint32_t dataSize) const {
    uint32_t fileSize = 36 + dataSize;
    uint16_t channels = 1;
    uint16_t bitsPerSample = 16;
    uint32_t byteRate = SAMPLE_RATE * channels * bitsPerSample / 8;
    uint16_t blockAlign = channels * bitsPerSample / 8;

    // RIFF header
    buf[0] = 'R'; buf[1] = 'I'; buf[2] = 'F'; buf[3] = 'F';
    memcpy(buf + 4, &fileSize, 4);
    buf[8] = 'W'; buf[9] = 'A'; buf[10] = 'V'; buf[11] = 'E';

    // fmt chunk
    buf[12] = 'f'; buf[13] = 'm'; buf[14] = 't'; buf[15] = ' ';
    uint32_t fmtSize = 16;
    memcpy(buf + 16, &fmtSize, 4);
    uint16_t audioFormat = 1; // PCM
    memcpy(buf + 20, &audioFormat, 2);
    memcpy(buf + 22, &channels, 2);
    uint32_t sr = SAMPLE_RATE;
    memcpy(buf + 24, &sr, 4);
    memcpy(buf + 28, &byteRate, 4);
    memcpy(buf + 32, &blockAlign, 2);
    memcpy(buf + 34, &bitsPerSample, 2);

    // data chunk
    buf[36] = 'd'; buf[37] = 'a'; buf[38] = 't'; buf[39] = 'a';
    memcpy(buf + 40, &dataSize, 4);
}

size_t VoiceRecorder::buildWav(uint8_t* outBuf, size_t outBufSize) const {
    uint32_t dataSize = _sampleCount * sizeof(int16_t);
    size_t totalSize = 44 + dataSize;

    if (totalSize > outBufSize) {
        Serial.printf("[VOICE] WAV buffer too small! Need %u, have %u\n", totalSize, outBufSize);
        // Truncate
        dataSize = outBufSize - 44;
        totalSize = outBufSize;
    }

    writeWavHeader(outBuf, dataSize);
    memcpy(outBuf + 44, _buffer, dataSize);

    Serial.printf("[VOICE] WAV built: %u bytes\n", totalSize);
    return totalSize;
}
