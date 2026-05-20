#pragma once

#include <algorithm>
#include <string>
#include <vector>

#include "../core/AIProviderRegistry.hpp"
#include "AIFallbackStrategy.hpp"

namespace native_ai {

class AIProviderSelector {
public:
    static std::vector<AIFallbackTarget> Select(
        const AIProviderRegistry& registry,
        const AIFallbackStrategy& strategy,
        const AICapabilities& required) {
        if (!strategy.targets.empty()) {
            return strategy.targets;
        }

        std::vector<AIFallbackTarget> out;
        for (const std::string& name : registry.ListProviderNames()) {
            auto descriptor = registry.GetDescriptor(name);
            if (!descriptor.ok || !Matches(descriptor.value.capabilities, required)) {
                continue;
            }
            if ((strategy.mode == AIRoutingMode::LocalFirst || strategy.mode == AIRoutingMode::PrivacyFirst) &&
                !descriptor.value.capabilities.localOffline) {
                continue;
            }
            out.push_back({name, ""});
        }
        return out;
    }

private:
    static bool Matches(const AICapabilities& caps, const AICapabilities& required) {
        if (required.chat && !caps.chat) return false;
        if (required.streaming && !caps.streaming) return false;
        if (required.embeddings && !caps.embeddings) return false;
        if (required.reranking && !caps.reranking) return false;
        if (required.webSearch && !caps.webSearch) return false;
        if (required.tools && !caps.tools) return false;
        if (required.structuredOutput && !caps.structuredOutput) return false;
        if (required.vision && !caps.vision) return false;
        if (required.audioInput && !caps.audioInput) return false;
        if (required.audioOutput && !caps.audioOutput) return false;
        if (required.imageGeneration && !caps.imageGeneration) return false;
        if (required.videoGeneration && !caps.videoGeneration) return false;
        if (required.speechToText && !caps.speechToText) return false;
        if (required.textToSpeech && !caps.textToSpeech) return false;
        return true;
    }
};

} // namespace native_ai
