#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>

namespace native_ai {

struct AIRetryPolicy {
    int maxRetries = 2;
    int initialDelayMs = 250;
    int maxDelayMs = 8000;
    double backoffMultiplier = 2.0;
    bool retryRateLimits = true;
    bool retryNetworkFailures = true;
    bool retryServerErrors = true;

    bool ShouldRetryHttpStatus(long status) const {
        if (status == 408) {
            return true;
        }
        if (status == 429) {
            return retryRateLimits;
        }
        if (status >= 500 && status <= 599) {
            return retryServerErrors;
        }
        return false;
    }

    int DelayForAttemptMs(int attempt) const {
        if (attempt <= 0) {
            return std::max(0, initialDelayMs);
        }

        double delay = static_cast<double>(std::max(0, initialDelayMs));
        for (int i = 0; i < attempt; ++i) {
            delay *= backoffMultiplier;
            if (delay >= static_cast<double>(maxDelayMs)) {
                return std::max(0, maxDelayMs);
            }
        }

        return std::min(std::max(0, maxDelayMs), static_cast<int>(std::llround(delay)));
    }
};

} // namespace native_ai
