#include "../core/AI.hpp"

using namespace native_ai;

TextToSpeechRequest MakeTextToSpeechRequest() {
    TextToSpeechRequest request;
    request.model = "example-tts-model";
    request.voice = "default";
    request.text = "Hello from Native AI.";
    request.mimeType = "audio/mpeg";
    return request;
}
