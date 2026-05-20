#include "../core/AI.hpp"

using namespace native_ai;

SpeechToTextRequest MakeSpeechToTextRequest(const std::string& audioBase64) {
    SpeechToTextRequest request;
    request.model = "example-stt-model";
    request.mimeType = "audio/wav";
    request.text = audioBase64;
    return request;
}
