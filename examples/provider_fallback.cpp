#include "../core/AI.hpp"

using namespace native_ai;

AIFallbackStrategy MakeFallbackStrategy() {
    AIFallbackStrategy strategy;
    strategy.mode = AIRoutingMode::CapabilityMatch;
    strategy.targets.push_back({"openai", "primary-model"});
    strategy.targets.push_back({"openrouter", "fallback/model"});
    strategy.targets.push_back({"ollama", "local-model"});
    return strategy;
}
