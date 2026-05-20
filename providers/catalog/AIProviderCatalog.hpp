#pragma once

#include "../../core/AIProviderRegistry.hpp"

namespace native_ai {

class AIProviderCatalog {
public:
    static void RegisterDefaults(AIProviderRegistry& registry);
};

} // namespace native_ai
