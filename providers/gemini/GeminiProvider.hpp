#pragma once

#include "../../core/AIJson.hpp"
#include "../../core/AIProvider.hpp"

namespace native_ai {

class GeminiProvider : public AIProvider {
public:
    explicit GeminiProvider(AIProviderConfig config);

    const AIProviderDescriptor& Descriptor() const override;
    const AIProviderConfig& Config() const override;

    AIResult<HttpRequest> BuildChatHttpRequest(const AIChatRequest& request, bool stream) const override;
    AIResult<AIChatResponse> ParseChatResponse(const HttpResponse& response) const override;
    AIResult<AIStreamEvent> ParseStreamEvent(const std::string& eventLine) const override;
    AIResult<HttpRequest> BuildEmbeddingHttpRequest(const AIEmbeddingRequest& request) const override;
    AIResult<AIEmbeddingResponse> ParseEmbeddingResponse(const HttpResponse& response) const override;
    AIResult<HttpRequest> BuildListModelsHttpRequest() const override;
    AIResult<AIModelListResponse> ParseListModelsResponse(const HttpResponse& response) const override;

private:
    AIProviderConfig config_;
    AIProviderDescriptor descriptor_;
};

} // namespace native_ai
