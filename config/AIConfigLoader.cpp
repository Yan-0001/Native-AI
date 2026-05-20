#include "AIConfigLoader.hpp"

#include <algorithm>
#include <cctype>
#include <cstdlib>

namespace native_ai {
namespace {

bool ParseBool(const std::string& value) {
    std::string normalized = value;
    std::transform(normalized.begin(), normalized.end(), normalized.begin(), [](unsigned char c) {
        return static_cast<char>(std::tolower(c));
    });
    return normalized == "1" || normalized == "true" || normalized == "yes" || normalized == "on";
}

int ParsePositiveInt(const std::string& value, int fallback) {
    char* end = nullptr;
    long parsed = std::strtol(value.c_str(), &end, 10);
    if (!end || *end != '\0' || parsed < 0 || parsed > 2147483647L) {
        return fallback;
    }
    return static_cast<int>(parsed);
}

std::string NormalizeEnvToken(std::string value) {
    std::transform(value.begin(), value.end(), value.begin(), [](unsigned char c) {
        if (c == '-' || c == ' ') {
            return '_';
        }
        return static_cast<char>(std::toupper(c));
    });
    return value;
}

std::string HeaderNameFromEnvSuffix(std::string suffix) {
    std::string out;
    bool upperNext = true;
    for (char c : suffix) {
        if (c == '_') {
            out.push_back('-');
            upperNext = true;
            continue;
        }
        out.push_back(upperNext ? static_cast<char>(std::toupper(static_cast<unsigned char>(c)))
                                : static_cast<char>(std::tolower(static_cast<unsigned char>(c))));
        upperNext = false;
    }
    return out;
}

void ApplyPair(AIProviderConfig& config, const std::string& prefix, const std::string& key, const std::string& value) {
    if (key == prefix + "_API_KEY") {
        config.apiKey = value;
    } else if (key == prefix + "_BASE_URL") {
        config.baseUrl = value;
    } else if (key == prefix + "_MODEL") {
        config.defaultModel = value;
    } else if (key == prefix + "_ORGANIZATION") {
        config.organization = value;
    } else if (key == prefix + "_PROJECT_ID") {
        config.projectId = value;
    } else if (key == prefix + "_REGION") {
        config.region = value;
    } else if (key == prefix + "_API_VERSION") {
        config.apiVersion = value;
    } else if (key == prefix + "_CREDENTIALS_PROFILE") {
        config.credentialsProfile = value;
    } else if (key == prefix + "_TIMEOUT_MS") {
        config.timeoutMs = ParsePositiveInt(value, config.timeoutMs);
    } else if (key == prefix + "_RETRIES") {
        config.retry.maxRetries = ParsePositiveInt(value, config.retry.maxRetries);
    } else if (key == prefix + "_ENABLED") {
        config.enabled = ParseBool(value);
    } else {
        std::string headerPrefix = prefix + "_HEADER_";
        if (key.rfind(headerPrefix, 0) == 0) {
            config.customHeaders[HeaderNameFromEnvSuffix(key.substr(headerPrefix.size()))] = value;
        }
    }
}

} // namespace

std::string AIConfigLoader::EnvPrefixForProvider(const std::string& providerName) {
    return "AI_" + NormalizeEnvToken(AIProviderRegistry::NormalizeName(providerName));
}

AIResult<AIProviderConfig> AIConfigLoader::LoadProviderFromEnvironment(const std::string& providerName) {
    KeyValuePairs values;
    std::string prefix = EnvPrefixForProvider(providerName);
    const char* keys[] = {
        "API_KEY", "BASE_URL", "MODEL", "ORGANIZATION", "PROJECT_ID",
        "REGION", "API_VERSION", "CREDENTIALS_PROFILE", "TIMEOUT_MS",
        "RETRIES", "ENABLED"
    };

    for (const char* suffix : keys) {
        std::string key = prefix + "_" + suffix;
        const char* value = std::getenv(key.c_str());
        if (value) {
            values.emplace_back(key, value);
        }
    }
    return LoadProviderFromPairs(providerName, values);
}

AIResult<AIProviderConfig> AIConfigLoader::LoadProviderFromPairs(
    const std::string& providerName,
    const KeyValuePairs& values) {
    AIProviderConfig config;
    config.providerName = AIProviderRegistry::NormalizeName(providerName);
    std::string prefix = EnvPrefixForProvider(providerName);

    for (const auto& [key, value] : values) {
        ApplyPair(config, prefix, key, value);
    }

    return AIResult<AIProviderConfig>::Success(std::move(config));
}

} // namespace native_ai
