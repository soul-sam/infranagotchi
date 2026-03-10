#include "audio/VoiceChatManager.h"
#include "core/Config.h"
#include "core/EventBus.h"
#include <HTTPClient.h>
#include <ArduinoJson.h>

void VoiceChatManager::begin() {
    _recorder.begin();
    _state = VoiceChatState::IDLE;
    _statusText = "Segure V p/ falar";
    Serial.println("[VCHAT] VoiceChatManager ready");
}

void VoiceChatManager::loop() {
    // Continuously read mic samples while recording
    if (_state == VoiceChatState::RECORDING && _recorder.isRecording()) {
        _recorder.recordChunk();

        // Auto-stop after max time
        if (millis() - _recStart > MAX_RECORD_MS) {
            Serial.println("[VCHAT] Max recording time reached");
            stopAndSend();
        }
    }

    // Check if HTTP task completed
    if (_state == VoiceChatState::SENDING && _httpDone) {
        _httpDone = false;
        if (_httpSuccess) {
            _lastResponse = _httpResponse;
            _lastTranscription = _httpTranscription;

            if (_lastTranscription.length() > 0) {
                addChatMessage(_lastTranscription, true);
            }
            addChatMessage(_lastResponse, false);

            _statusText = "Segure V p/ falar";
            _state = VoiceChatState::DONE;
            EventBus::instance().publish(EventType::VOICE_RESPONSE_RECEIVED);
        } else {
            _lastResponse = _httpResponse;
            _statusText = "Erro! Tente de novo";
            _state = VoiceChatState::ERROR;
        }

        // Clean up task handle
        if (_httpTaskHandle) {
            _httpTaskHandle = nullptr;
        }
    }
}

void VoiceChatManager::startRecording() {
    if (_state == VoiceChatState::RECORDING || _state == VoiceChatState::SENDING) return;

    _recorder.startRecording();
    _state = VoiceChatState::RECORDING;
    _recStart = millis();
    _statusText = "Gravando...";

    Serial.println("[VCHAT] Push-to-talk: recording");
}

void VoiceChatManager::stopAndSend() {
    if (_state != VoiceChatState::RECORDING) return;

    _recorder.stopRecording();

    if (_recorder.getSampleCount() < 1600) { // < 0.1s at 16kHz
        _statusText = "Muito curto!";
        _state = VoiceChatState::IDLE;
        return;
    }

    _state = VoiceChatState::SENDING;
    _statusText = "Enviando...";
    _httpDone = false;
    _httpSuccess = false;

    // Launch HTTP request on core 0 (loop runs on core 1)
    xTaskCreatePinnedToCore(
        httpTask,
        "voice_http",
        8192,
        this,
        1,
        &_httpTaskHandle,
        0  // Core 0
    );
}

void VoiceChatManager::httpTask(void* param) {
    VoiceChatManager* self = (VoiceChatManager*)param;

    // Build WAV in PSRAM
    size_t wavMaxSize = 44 + (self->_recorder.getSampleCount() * sizeof(int16_t)) + 64;
    uint8_t* wavBuf = (uint8_t*)ps_malloc(wavMaxSize);
    if (!wavBuf) {
        wavBuf = (uint8_t*)malloc(wavMaxSize);
    }

    if (!wavBuf) {
        self->_httpResponse = "Sem memoria!";
        self->_httpSuccess = false;
        self->_httpDone = true;
        vTaskDelete(nullptr);
        return;
    }

    size_t wavSize = self->_recorder.buildWav(wavBuf, wavMaxSize);

    // Send via HTTP multipart/form-data
    HTTPClient http;
    String url = String("http://") + Config::VOICE_AI_HOST + ":" + String(Config::VOICE_AI_PORT) + "/voice";

    Serial.printf("[VCHAT] POST %s (%u bytes)\n", url.c_str(), wavSize);

    http.begin(url);
    http.setTimeout(15000);

    // Build multipart body manually
    String boundary = "----ESP32Boundary";
    String contentType = "multipart/form-data; boundary=" + boundary;

    // Part 1: device_id
    String bodyPrefix = "--" + boundary + "\r\n"
        "Content-Disposition: form-data; name=\"device_id\"\r\n\r\n"
        + String(Config::DEVICE_NAME) + "\r\n"
        "--" + boundary + "\r\n"
        "Content-Disposition: form-data; name=\"audio\"; filename=\"recording.wav\"\r\n"
        "Content-Type: audio/wav\r\n\r\n";

    String bodySuffix = "\r\n--" + boundary + "--\r\n";

    size_t totalSize = bodyPrefix.length() + wavSize + bodySuffix.length();
    uint8_t* body = (uint8_t*)ps_malloc(totalSize);
    if (!body) body = (uint8_t*)malloc(totalSize);

    if (!body) {
        free(wavBuf);
        self->_httpResponse = "Sem memoria HTTP!";
        self->_httpSuccess = false;
        self->_httpDone = true;
        vTaskDelete(nullptr);
        return;
    }

    size_t offset = 0;
    memcpy(body + offset, bodyPrefix.c_str(), bodyPrefix.length());
    offset += bodyPrefix.length();
    memcpy(body + offset, wavBuf, wavSize);
    offset += wavSize;
    memcpy(body + offset, bodySuffix.c_str(), bodySuffix.length());

    free(wavBuf);

    http.addHeader("Content-Type", contentType);
    int httpCode = http.POST(body, totalSize);

    free(body);

    if (httpCode == 200) {
        String payload = http.getString();
        JsonDocument doc;
        DeserializationError err = deserializeJson(doc, payload);

        if (!err) {
            self->_httpResponse = doc["response"].as<String>();
            self->_httpTranscription = doc["transcription"].as<String>();
            self->_httpSuccess = true;
            Serial.printf("[VCHAT] Response: %s\n", self->_httpResponse.c_str());
        } else {
            self->_httpResponse = "JSON corrompido...";
            self->_httpSuccess = false;
        }
    } else {
        self->_httpResponse = "HTTP " + String(httpCode);
        self->_httpSuccess = false;
        Serial.printf("[VCHAT] HTTP error: %d\n", httpCode);
    }

    http.end();
    self->_httpDone = true;
    vTaskDelete(nullptr);
}

VoiceChatState VoiceChatManager::getState() const {
    return _state;
}

const String& VoiceChatManager::getLastResponse() const {
    return _lastResponse;
}

const String& VoiceChatManager::getLastTranscription() const {
    return _lastTranscription;
}

const String& VoiceChatManager::getStatusText() const {
    return _statusText;
}

void VoiceChatManager::addChatMessage(const String& text, bool isUser) {
    size_t idx = (_chatHead + _chatCount) % MAX_CHAT_HISTORY;
    if (_chatCount >= MAX_CHAT_HISTORY) {
        _chatHead = (_chatHead + 1) % MAX_CHAT_HISTORY;
    } else {
        _chatCount++;
    }
    _chatHistory[idx] = {text, isUser};
}

const ChatMessage* VoiceChatManager::getChatHistory() const {
    return _chatHistory;
}

size_t VoiceChatManager::getChatCount() const {
    return _chatCount;
}
