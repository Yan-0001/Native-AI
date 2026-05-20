#pragma once

#include <cstdlib>
#include <map>
#include <string>
#include <utility>
#include <vector>

#include "../core/AIConfig.hpp"
#include "../core/AIError.hpp"
#include "../core/AIProviderRegistry.hpp"

namespace native_ai {

class AIConfigLoader {
public:
    using KeyValuePairs = std::vector<std::pair<std::string, std::string>>;

    static AIResult<AIProviderConfig> LoadProviderFromEnvironment(const std::string& providerName);
    static AIResult<AIProviderConfig> LoadProviderFromPairs(
        const std::string& providerName,
        const KeyValuePairs& values);

private:
    static std::string EnvPrefixForProvider(const std::string& providerName);
};

} // namespace native_ai
