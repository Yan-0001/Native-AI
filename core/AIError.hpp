#pragma once

#include <string>
#include <utility>

namespace native_ai {

enum class AIErrorCode {
    None,
    InvalidConfig,
    InvalidRequest,
    Authentication,
    PermissionDenied,
    NotFound,
    RateLimited,
    Timeout,
    Network,
    ProviderUnavailable,
    Http,
    Serialization,
    UnsupportedCapability,
    Cancelled,
    Unknown
};

struct AIError {
    AIErrorCode code = AIErrorCode::None;
    std::string provider;
    std::string message;
    long httpStatus = 0;
    std::string requestId;
};

template <typename T>
struct AIResult {
    bool ok = false;
    T value {};
    AIError error {};

    static AIResult<T> Success(T result) {
        AIResult<T> out;
        out.ok = true;
        out.value = std::move(result);
        return out;
    }

    static AIResult<T> Failure(AIError error) {
        AIResult<T> out;
        out.ok = false;
        out.error = std::move(error);
        return out;
    }
};

inline AIError MakeError(AIErrorCode code, std::string provider, std::string message, long httpStatus = 0) {
    AIError error;
    error.code = code;
    error.provider = std::move(provider);
    error.message = std::move(message);
    error.httpStatus = httpStatus;
    return error;
}

} // namespace native_ai
