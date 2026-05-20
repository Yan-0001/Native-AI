#pragma once

#include <map>
#include <memory>

#include "../core/AIClient.hpp"
#include "../core/AIProviderRegistry.hpp"
#include "AIProviderSelector.hpp"

namespace native_ai {

class AIRouter {
public:
    AIRouter(AIProviderRegistry registry, IAIHttpClientPtr httpClient)
        : registry_(std::move(registry)),
          httpClient_(std::move(httpClient)) {
    }

    void SetProviderConfig(AIProviderConfig config) {
        configs_[AIProviderRegistry::NormalizeName(config.providerName)] = std::move(config);
    }

    AIResult<AIChatResponse> Chat(const AIChatRequest& request, const AIFallbackStrategy& strategy) {
        AICapabilities required;
        required.chat = true;
        required.streaming = false;
        required.tools = !request.tools.empty();
        required.structuredOutput = request.responseFormat.type != AIResponseFormatType::Text;

        std::vector<AIFallbackTarget> targets = AIProviderSelector::Select(registry_, strategy, required);
        if (targets.empty()) {
            return AIResult<AIChatResponse>::Failure(MakeError(
                AIErrorCode::NotFound,
                "router",
                "No provider matched the routing strategy"));
        }

        AIError lastError;
        for (const AIFallbackTarget& target : targets) {
            AIProviderConfig config = ConfigForTarget(target);
            auto provider = registry_.CreateProvider(config);
            if (!provider.ok) {
                lastError = provider.error;
                continue;
            }

            AIChatRequest routedRequest = request;
            if (!target.model.empty()) {
                routedRequest.model = target.model;
            }
            AIClient client(provider.value, httpClient_);
            auto response = client.Chat(routedRequest);
            if (response.ok) {
                return response;
            }
            lastError = response.error;
            if (lastError.code == AIErrorCode::Authentication ||
                lastError.code == AIErrorCode::PermissionDenied ||
                lastError.code == AIErrorCode::InvalidRequest) {
                continue;
            }
        }

        return AIResult<AIChatResponse>::Failure(lastError);
    }

private:
    AIProviderConfig ConfigForTarget(const AIFallbackTarget& target) const {
        std::string key = AIProviderRegistry::NormalizeName(target.providerName);
        auto it = configs_.find(key);
        if (it != configs_.end()) {
            AIProviderConfig config = it->second;
            config.providerName = key;
            return config;
        }

        AIProviderConfig config;
        config.providerName = key;
        return config;
    }

    AIProviderRegistry registry_;
    IAIHttpClientPtr httpClient_;
    std::map<std::string, AIProviderConfig> configs_;
};

} // namespace native_ai
