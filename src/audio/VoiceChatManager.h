#pragma once

#include <Arduino.h>
#include "audio/VoiceRecorder.h"

enum class VoiceChatState {
    IDLE,
    RECORDING,
    SENDING,
    DONE,
    ERROR,
};

struct ChatMessage {
    String text;
    bool isUser;  // true = user transcription, false = AI response
};

class VoiceChatManager {
public:
    void begin();
    void loop();

    void startRecording();
    void stopAndSend();

    VoiceChatState getState() const;
    const String& getLastResponse() const;
    const String& getLastTranscription() const;
    const String& getStatusText() const;

    // Chat history (circular, last N messages)
    static constexpr size_t MAX_CHAT_HISTORY = 6;
    const ChatMessage* getChatHistory() const;
    size_t getChatCount() const;

private:
    void addChatMessage(const String& text, bool isUser);

    VoiceRecorder _recorder;
    VoiceChatState _state = VoiceChatState::IDLE;

    String _lastResponse;
    String _lastTranscription;
    String _statusText = "Segure V p/ falar";

    // Recording pulse (continuous read while holding)
    unsigned long _recStart = 0;
    static constexpr unsigned long MAX_RECORD_MS = 10000;

    // Chat history ring buffer
    ChatMessage _chatHistory[MAX_CHAT_HISTORY];
    size_t _chatCount = 0;
    size_t _chatHead = 0;

    // HTTP task runs on separate core
    static void httpTask(void* param);
    TaskHandle_t _httpTaskHandle = nullptr;
    volatile bool _httpDone = false;
    String _httpResponse;
    String _httpTranscription;
    bool _httpSuccess = false;
};
