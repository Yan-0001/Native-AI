#include "../core/AI.hpp"

using namespace native_ai;

AIChatRequest MakeAudioInputRequest(const std::string& wavBase64) {
    AIChatRequest request;
    request.model = "example-audio-model";
    AIMessage message;
    message.role = AIRole::User;
    message.parts.push_back(AIContentPart::Text("Summarize this audio."));
    AIContentPart audio;
    audio.type = AIContentType::AudioBase64;
    audio.mimeType = "audio/wav";
    audio.data = wavBase64;
    message.parts.push_back(audio);
    request.messages.push_back(message);
    return request;
}
