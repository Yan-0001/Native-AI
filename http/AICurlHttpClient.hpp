#pragma once

#include "AIHttp.hpp"

namespace native_ai {

class AICurlHttpClient final : public IAIHttpClient {
public:
    AIResult<HttpResponse> Execute(const HttpRequest& request) override;
};

} // namespace native_ai
