#include "../core/AI.hpp"

#include <iostream>

using namespace native_ai;

int main() {
    AIProviderRegistry registry;
    AIProviderCatalog::RegisterDefaults(registry);

    auto config = AIConfigLoader::LoadProviderFromEnvironment("openai");
    if (!config.ok) {
        std::cerr << config.error.message << '\n';
        return 1;
    }

    auto provider = registry.CreateProvider(config.value);
    if (!provider.ok) {
        std::cerr << provider.error.message << '\n';
        return 1;
    }

    AIChatRequest request;
    request.messages.push_back(AIMessage::Text(AIRole::User, "Write one short sentence."));

    AIClient client(provider.value, std::make_shared<AICurlHttpClient>());
    auto response = client.Chat(request);
    if (!response.ok) {
        std::cerr << response.error.message << '\n';
        return 1;
    }

    std::cout << response.value.messages.front().Text() << '\n';
    return 0;
}
