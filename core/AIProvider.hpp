#pragma once

#include <memory>
#include <string>
#include <vector>

#include "../http/AIHttp.hpp"
#include "AICapability.hpp"
#include "AIConfig.hpp"
#include "AIError.hpp"
#include "AIModels.hpp"

namespace native_ai {

class AIProvider {
public:
    virtual ~AIProvider() = default;

    virtual const AIProviderDescriptor& Descriptor() const = 0;
    virtual const AIProviderConfig& Config() const = 0;

    virtual AIResult<HttpRequest> BuildChatHttpRequest(const AIChatRequest& request, bool stream) const = 0;
    virtual AIResult<AIChatResponse> ParseChatResponse(const HttpResponse& response) const = 0;
    virtual AIResult<AIStreamEvent> ParseStreamEvent(const std::string& eventLine) const = 0;

    virtual AIResult<HttpRequest> BuildListModelsHttpRequest() const {
        return AIResult<HttpRequest>::Failure(MakeError(
            AIErrorCode::UnsupportedCapability,
            Descriptor().name,
            "Model listing is not implemented by this provider adapter"));
    }

    virtual AIResult<AIModelListResponse> ParseListModelsResponse(const HttpResponse& response) const {
        (void)response;
        return AIResult<AIModelListResponse>::Failure(MakeError(
            AIErrorCode::UnsupportedCapability,
            Descriptor().name,
            "Model listing is not implemented by this provider adapter"));
    }

    virtual AIResult<HttpRequest> BuildEmbeddingHttpRequest(const AIEmbeddingRequest& request) const {
        (void)request;
        return AIResult<HttpRequest>::Failure(MakeError(
            AIErrorCode::UnsupportedCapability,
            Descriptor().name,
            "Embeddings are not implemented by this provider adapter"));
    }

    virtual AIResult<AIEmbeddingResponse> ParseEmbeddingResponse(const HttpResponse& response) const {
        (void)response;
        return AIResult<AIEmbeddingResponse>::Failure(MakeError(
            AIErrorCode::UnsupportedCapability,
            Descriptor().name,
            "Embeddings are not implemented by this provider adapter"));
    }
};

using AIProviderPtr = std::shared_ptr<AIProvider>;

} // namespace native_ai
