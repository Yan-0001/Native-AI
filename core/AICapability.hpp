#pragma once

#include <string>
#include <vector>

namespace native_ai {

struct AICapabilities {
    bool chat = false;
    bool textGeneration = false;
    bool streaming = false;
    bool embeddings = false;
    bool reranking = false;
    bool webSearch = false;
    bool tools = false;
    bool structuredOutput = false;
    bool vision = false;
    bool audioInput = false;
    bool audioOutput = false;
    bool imageGeneration = false;
    bool videoGeneration = false;
    bool speechToText = false;
    bool textToSpeech = false;
    bool modelListing = false;
    bool tokenUsage = false;
    bool systemMessages = false;
    bool reasoning = false;
    bool customBaseUrl = true;
    bool openAICompatible = false;
    bool localOffline = false;
};

struct AIProviderDescriptor {
    std::string name;
    std::string displayName;
    std::string category;
    std::string adapterKind;
    std::string envPrefix;
    int tier = 3;
    AICapabilities capabilities;
};

inline AICapabilities ChatBaseCapabilities() {
    AICapabilities caps;
    caps.chat = true;
    caps.textGeneration = true;
    caps.tokenUsage = true;
    caps.systemMessages = true;
    return caps;
}

inline AICapabilities OpenAICompatibleCapabilities() {
    AICapabilities caps = ChatBaseCapabilities();
    caps.streaming = true;
    caps.embeddings = true;
    caps.tools = true;
    caps.structuredOutput = true;
    caps.vision = true;
    caps.imageGeneration = true;
    caps.modelListing = true;
    caps.openAICompatible = true;
    return caps;
}

inline AICapabilities AnthropicCapabilities() {
    AICapabilities caps = ChatBaseCapabilities();
    caps.streaming = true;
    caps.tools = true;
    caps.structuredOutput = true;
    caps.vision = true;
    caps.modelListing = true;
    return caps;
}

inline AICapabilities GeminiCapabilities() {
    AICapabilities caps = ChatBaseCapabilities();
    caps.streaming = true;
    caps.embeddings = true;
    caps.tools = true;
    caps.structuredOutput = true;
    caps.vision = true;
    caps.audioInput = true;
    caps.videoGeneration = true;
    caps.modelListing = true;
    return caps;
}

} // namespace native_ai
