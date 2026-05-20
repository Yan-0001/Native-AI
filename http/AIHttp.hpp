#pragma once

#include <map>
#include <memory>
#include <string>

#include "../core/AIError.hpp"

namespace native_ai {

struct HttpRequest {
    std::string method = "POST";
    std::string url;
    std::map<std::string, std::string> headers;
    std::string body;
    int timeoutMs = 30000;
};

struct HttpResponse {
    long httpStatus = 0;
    std::map<std::string, std::string> headers;
    std::string body;
};

class IAIHttpClient {
public:
    virtual ~IAIHttpClient() = default;
    virtual AIResult<HttpResponse> Execute(const HttpRequest& request) = 0;
};

using IAIHttpClientPtr = std::shared_ptr<IAIHttpClient>;

} // namespace native_ai
