#pragma once

#include <string>
#include <vector>

namespace native_ai {

enum class AIRoutingMode {
    Manual,
    CapabilityMatch,
    Cheapest,
    Fastest,
    HighestQuality,
    BestContextLength,
    BestToolCalling,
    BestStructuredOutput,
    BestMultimodal,
    LocalFirst,
    PrivacyFirst
};

struct AIFallbackTarget {
    std::string providerName;
    std::string model;
};

struct AIFallbackStrategy {
    AIRoutingMode mode = AIRoutingMode::CapabilityMatch;
    std::vector<AIFallbackTarget> targets;
    bool retrySameProviderFirst = true;
};

} // namespace native_ai
