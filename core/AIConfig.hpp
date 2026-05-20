#pragma once

#include <map>
#include <sstream>
#include <string>
#include <utility>

#include "AIRetry.hpp"

namespace native_ai {

struct AIProviderConfig {
    std::string providerName;
    std::string apiKey;
    std::string baseUrl;
    std::string defaultModel;
    std::string organization;
    std::string projectId;
    std::string region;
    std::string apiVersion;
    std::string credentialsProfile;
    int timeoutMs = 30000;
    bool enabled = true;
    AIRetryPolicy retry;
    std::map<std::string, std::string> customHeaders;

    std::string RedactedSummary() const {
        std::ostringstream out;
        out << "provider=" << providerName
            << " enabled=" << (enabled ? "true" : "false")
            << " baseUrl=" << (baseUrl.empty() ? "<unset>" : baseUrl)
            << " defaultModel=" << (defaultModel.empty() ? "<unset>" : "<set>")
            << " apiKey=" << (apiKey.empty() ? "<unset>" : "<redacted>")
            << " organization=" << (organization.empty() ? "<unset>" : "<set>")
            << " projectId=" << (projectId.empty() ? "<unset>" : "<set>")
            << " region=" << (region.empty() ? "<unset>" : region)
            << " apiVersion=" << (apiVersion.empty() ? "<unset>" : apiVersion)
            << " timeoutMs=" << timeoutMs
            << " retries=" << retry.maxRetries;
        return out.str();
    }
};

} // namespace native_ai
