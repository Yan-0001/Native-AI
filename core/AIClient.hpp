#pragma once

#include <chrono>
#include <memory>
#include <thread>

#include "../http/AIHttp.hpp"
#include "AIProvider.hpp"

namespace native_ai {

class AIClient {
public:
    AIClient(AIProviderPtr provider, IAIHttpClientPtr httpClient)
        : provider_(std::move(provider)),
          httpClient_(std::move(httpClient)) {
    }

    AIResult<AIChatResponse> Chat(const AIChatRequest& request) {
        if (!provider_ || !httpClient_) {
            return AIResult<AIChatResponse>::Failure(MakeError(
                AIErrorCode::InvalidConfig,
                "client",
                "Missing provider or HTTP client"));
        }

        auto built = provider_->BuildChatHttpRequest(request, false);
        if (!built.ok) {
            return AIResult<AIChatResponse>::Failure(built.error);
        }

        auto response = ExecuteWithRetry(built.value, provider_->Config().retry);
        if (!response.ok) {
            return AIResult<AIChatResponse>::Failure(response.error);
        }
        return provider_->ParseChatResponse(response.value);
    }

    AIResult<AIEmbeddingResponse> Embed(const AIEmbeddingRequest& request) {
        if (!provider_ || !httpClient_) {
            return AIResult<AIEmbeddingResponse>::Failure(MakeError(
                AIErrorCode::InvalidConfig,
                "client",
                "Missing provider or HTTP client"));
        }

        auto built = provider_->BuildEmbeddingHttpRequest(request);
        if (!built.ok) {
            return AIResult<AIEmbeddingResponse>::Failure(built.error);
        }

        auto response = ExecuteWithRetry(built.value, provider_->Config().retry);
        if (!response.ok) {
            return AIResult<AIEmbeddingResponse>::Failure(response.error);
        }
        return provider_->ParseEmbeddingResponse(response.value);
    }

    AIResult<AIModelListResponse> ListModels() {
        if (!provider_ || !httpClient_) {
            return AIResult<AIModelListResponse>::Failure(MakeError(
                AIErrorCode::InvalidConfig,
                "client",
                "Missing provider or HTTP client"));
        }

        auto built = provider_->BuildListModelsHttpRequest();
        if (!built.ok) {
            return AIResult<AIModelListResponse>::Failure(built.error);
        }

        auto response = ExecuteWithRetry(built.value, provider_->Config().retry);
        if (!response.ok) {
            return AIResult<AIModelListResponse>::Failure(response.error);
        }
        return provider_->ParseListModelsResponse(response.value);
    }

private:
    AIResult<HttpResponse> ExecuteWithRetry(const HttpRequest& request, const AIRetryPolicy& retry) {
        AIResult<HttpResponse> last;
        for (int attempt = 0; attempt <= retry.maxRetries; ++attempt) {
            last = httpClient_->Execute(request);
            if (last.ok && !retry.ShouldRetryHttpStatus(last.value.httpStatus)) {
                return last;
            }
            if (!last.ok && !retry.retryNetworkFailures) {
                return last;
            }
            if (attempt < retry.maxRetries) {
                std::this_thread::sleep_for(std::chrono::milliseconds(retry.DelayForAttemptMs(attempt)));
            }
        }
        return last;
    }

    AIProviderPtr provider_;
    IAIHttpClientPtr httpClient_;
};

} // namespace native_ai
