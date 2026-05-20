#include "../core/AI.hpp"

using namespace native_ai;

AIProviderConfig MakeLocalOllamaConfig() {
    AIProviderConfig config;
    config.providerName = "ollama";
    config.baseUrl = "http://127.0.0.1:11434/v1";
    config.defaultModel = "local-model";
    config.timeoutMs = 60000;
    return config;
}
