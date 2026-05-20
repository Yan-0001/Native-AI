#pragma once

#include <algorithm>
#include <cctype>
#include <functional>
#include <map>
#include <memory>
#include <string>
#include <vector>

#include "AIProvider.hpp"

namespace native_ai {

class AIProviderRegistry {
public:
    using Factory = std::function<AIProviderPtr(const AIProviderConfig&)>;

    void RegisterDescriptor(AIProviderDescriptor descriptor, Factory factory) {
        std::string key = NormalizeName(descriptor.name);
        descriptor.name = key;
        descriptors_[key] = std::move(descriptor);
        factories_[key] = std::move(factory);
    }

    bool HasProvider(const std::string& name) const {
        return descriptors_.find(NormalizeName(name)) != descriptors_.end();
    }

    AIResult<AIProviderDescriptor> GetDescriptor(const std::string& name) const {
        auto it = descriptors_.find(NormalizeName(name));
        if (it == descriptors_.end()) {
            return AIResult<AIProviderDescriptor>::Failure(MakeError(
                AIErrorCode::NotFound,
                name,
                "Provider is not registered"));
        }
        return AIResult<AIProviderDescriptor>::Success(it->second);
    }

    AIResult<AIProviderPtr> CreateProvider(const AIProviderConfig& config) const {
        std::string key = NormalizeName(config.providerName);
        auto it = factories_.find(key);
        if (it == factories_.end()) {
            return AIResult<AIProviderPtr>::Failure(MakeError(
                AIErrorCode::NotFound,
                key,
                "Provider is not registered"));
        }
        return AIResult<AIProviderPtr>::Success(it->second(config));
    }

    std::vector<std::string> ListProviderNames() const {
        std::vector<std::string> names;
        names.reserve(descriptors_.size());
        for (const auto& [name, ignored] : descriptors_) {
            (void)ignored;
            names.push_back(name);
        }
        return names;
    }

    static std::string NormalizeName(std::string name) {
        std::transform(name.begin(), name.end(), name.begin(), [](unsigned char c) {
            if (c == '_' || c == ' ') {
                return '-';
            }
            return static_cast<char>(std::tolower(c));
        });
        return name;
    }

private:
    std::map<std::string, AIProviderDescriptor> descriptors_;
    std::map<std::string, Factory> factories_;
};

} // namespace native_ai
