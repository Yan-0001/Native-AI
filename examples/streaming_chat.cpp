#include "../core/AI.hpp"

#include <iostream>

using namespace native_ai;

int main() {
    AIProviderConfig config;
    config.providerName = "openrouter";
    config.baseUrl = "https://openrouter.ai/api/v1";
    config.apiKey = "replace-with-secure-config";
    config.defaultModel = "provider/model";

    OpenAICompatibleProvider provider(config);

    AIChatRequest request;
    request.messages.push_back(AIMessage::Text(AIRole::User, "Stream a short greeting."));

    auto httpRequest = provider.BuildChatHttpRequest(request, true);
    if (!httpRequest.ok) {
        std::cerr << httpRequest.error.message << '\n';
        return 1;
    }

    // Send httpRequest.value with an SSE-capable HTTP client and pass each
    // "data:" line to ParseStreamEvent.
    auto parsed = provider.ParseStreamEvent("data: {\"choices\":[{\"delta\":{\"content\":\"Hello\"}}]}");
    if (parsed.ok) {
        std::cout << parsed.value.delta << '\n';
    }
    return 0;
}
