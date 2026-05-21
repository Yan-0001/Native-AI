#include "OpenAICompatibleProvider.hpp"

#include "../../core/AIProviderRegistry.hpp"

#include <cctype>
#include <sstream>

namespace native_ai {
namespace {

std::string ModelForRequest(const AIProviderConfig& config, const std::string& requestModel) {
    return requestModel.empty() ? config.defaultModel : requestModel;
}

std::string StripSsePrefix(std::string eventLine) {
    const std::string prefix = "data:";
    if (eventLine.rfind(prefix, 0) == 0) {
        eventLine.erase(0, prefix.size());
    }
    while (!eventLine.empty() && std::isspace(static_cast<unsigned char>(eventLine.front()))) {
        eventLine.erase(eventLine.begin());
    }
    return eventLine;
}

std::string JsonDump(const AIJson& json) {
    return json.is_null() ? std::string("{}") : json.dump();
}

} // namespace

std::string JoinUrl(std::string baseUrl, const std::string& path) {
    while (!baseUrl.empty() && baseUrl.back() == '/') {
        baseUrl.pop_back();
    }
    if (path.empty()) {
        return baseUrl;
    }
    if (path.front() == '/') {
        return baseUrl + path;
    }
    return baseUrl + "/" + path;
}

AIErrorCode ClassifyHttpStatus(long status) {
    if (status == 401) {
        return AIErrorCode::Authentication;
    }
    if (status == 403) {
        return AIErrorCode::PermissionDenied;
    }
    if (status == 404) {
        return AIErrorCode::NotFound;
    }
    if (status == 408) {
        return AIErrorCode::Timeout;
    }
    if (status == 429) {
        return AIErrorCode::RateLimited;
    }
    if (status >= 500 && status <= 599) {
        return AIErrorCode::ProviderUnavailable;
    }
    if (status >= 400) {
        return AIErrorCode::Http;
    }
    return AIErrorCode::None;
}

OpenAICompatibleProvider::OpenAICompatibleProvider(AIProviderConfig config)
    : config_(std::move(config)) {
    descriptor_.name = AIProviderRegistry::NormalizeName(config_.providerName.empty() ? "openai-compatible" : config_.providerName);
    descriptor_.displayName = descriptor_.name;
    descriptor_.category = "openai-compatible";
    descriptor_.adapterKind = "openai-compatible";
    descriptor_.envPrefix = "AI_" + descriptor_.name;
    descriptor_.capabilities = OpenAICompatibleCapabilities();
}

const AIProviderDescriptor& OpenAICompatibleProvider::Descriptor() const {
    return descriptor_;
}

const AIProviderConfig& OpenAICompatibleProvider::Config() const {
    return config_;
}

AIResult<HttpRequest> OpenAICompatibleProvider::BuildChatHttpRequest(const AIChatRequest& request, bool stream) const {
    std::string model = ModelForRequest(config_, request.model);
    if (model.empty()) {
        return AIResult<HttpRequest>::Failure(MakeError(
            AIErrorCode::InvalidRequest,
            descriptor_.name,
            "Missing model"));
    }
    if (config_.baseUrl.empty()) {
        return AIResult<HttpRequest>::Failure(MakeError(
            AIErrorCode::InvalidConfig,
            descriptor_.name,
            "Missing base URL"));
    }

    AIJson body = {
        {"model", model},
        {"messages", AIJson::array()},
        {"stream", stream}
    };
    for (const AIMessage& message : request.messages) {
        body["messages"].push_back(OpenAIMessageToJson(message));
    }
    if (request.maxTokens > 0) {
        body["max_tokens"] = request.maxTokens;
    }
    if (request.temperature >= 0.0) {
        body["temperature"] = request.temperature;
    }
    if (!request.tools.empty()) {
        body["tools"] = AIJson::array();
        for (const AITool& tool : request.tools) {
            body["tools"].push_back(OpenAIToolToJson(tool));
        }
        body["tool_choice"] = "auto";
    }

    AIJson responseFormat = StructuredOutputToOpenAI(request.responseFormat);
    if (!responseFormat.is_null()) {
        body["response_format"] = responseFormat;
    }

    HttpRequest http;
    http.url = JoinUrl(config_.baseUrl, "/chat/completions");
    http.timeoutMs = config_.timeoutMs;
    http.headers["Content-Type"] = "application/json";
    if (!config_.apiKey.empty()) {
        http.headers["Authorization"] = "Bearer " + config_.apiKey;
    }
    if (!config_.organization.empty()) {
        http.headers["OpenAI-Organization"] = config_.organization;
    }
    if (!config_.projectId.empty()) {
        http.headers["OpenAI-Project"] = config_.projectId;
    }
    for (const auto& [key, value] : config_.customHeaders) {
        http.headers[key] = value;
    }
    http.body = body.dump();
    return AIResult<HttpRequest>::Success(std::move(http));
}

AIResult<AIChatResponse> OpenAICompatibleProvider::ParseChatResponse(const HttpResponse& response) const {
    if (response.httpStatus >= 400) {
        return AIResult<AIChatResponse>::Failure(MakeError(
            ClassifyHttpStatus(response.httpStatus),
            descriptor_.name,
            response.body.empty() ? "Provider returned HTTP error" : response.body,
            response.httpStatus));
    }

    auto parsed = ParseJsonObject(descriptor_.name, response.body);
    if (!parsed.ok) {
        return AIResult<AIChatResponse>::Failure(parsed.error);
    }

    const AIJson& json = parsed.value;
    AIChatResponse out;
    out.provider = descriptor_.name;
    out.id = json.value("id", "");
    out.model = json.value("model", "");
    out.rawJson = response.body;

    const AIJson& choices = json.value("choices", AIJson::array());
    if (!choices.empty()) {
        const AIJson& first = choices[0];
        out.finishReason = first.value("finish_reason", "");
        const AIJson& message = first.value("message", AIJson::object());

        AIMessage assistant;
        assistant.role = RoleFromString(message.value("role", "assistant"));
        if (message.contains("content")) {
            if (message["content"].is_string()) {
                assistant.parts.push_back(AIContentPart::Text(message["content"].get<std::string>()));
            } else if (message["content"].is_array()) {
                for (const AIJson& part : message["content"]) {
                    if (part.value("type", "") == "text") {
                        assistant.parts.push_back(AIContentPart::Text(part.value("text", "")));
                    }
                }
            }
        }
        if (!assistant.parts.empty()) {
            out.messages.push_back(std::move(assistant));
        }

        const AIJson& toolCalls = message.value("tool_calls", AIJson::array());
        for (const AIJson& call : toolCalls) {
            const AIJson& fn = call.value("function", AIJson::object());
            AIToolCall toolCall;
            toolCall.id = call.value("id", "");
            toolCall.name = fn.value("name", "");
            toolCall.argumentsJson = fn.value("arguments", std::string("{}"));
            out.toolCalls.push_back(std::move(toolCall));
        }
    }

    const AIJson& usage = json.value("usage", AIJson::object());
    out.usage.promptTokens = usage.value("prompt_tokens", 0);
    out.usage.completionTokens = usage.value("completion_tokens", 0);
    out.usage.totalTokens = usage.value("total_tokens", out.usage.promptTokens + out.usage.completionTokens);
    return AIResult<AIChatResponse>::Success(std::move(out));
}

AIResult<AIStreamEvent> OpenAICompatibleProvider::ParseStreamEvent(const std::string& eventLine) const {
    std::string payload = StripSsePrefix(eventLine);
    if (payload.empty()) {
        return AIResult<AIStreamEvent>::Failure(MakeError(
            AIErrorCode::Serialization,
            descriptor_.name,
            "Empty stream event"));
    }
    if (payload == "[DONE]") {
        AIStreamEvent event;
        event.type = AIStreamEventType::Done;
        return AIResult<AIStreamEvent>::Success(std::move(event));
    }

    auto parsed = ParseJsonObject(descriptor_.name, payload);
    if (!parsed.ok) {
        return AIResult<AIStreamEvent>::Failure(parsed.error);
    }

    AIStreamEvent event;
    event.rawJson = payload;
    const AIJson& choices = parsed.value.value("choices", AIJson::array());
    if (!choices.empty()) {
        const AIJson& delta = choices[0].value("delta", AIJson::object());
        if (delta.contains("content") && delta["content"].is_string()) {
            event.type = AIStreamEventType::Delta;
            event.delta = delta["content"].get<std::string>();
        }
        const AIJson& toolCalls = delta.value("tool_calls", AIJson::array());
        if (!toolCalls.empty()) {
            event.type = AIStreamEventType::ToolCallDelta;
            const AIJson& call = toolCalls[0];
            const AIJson& fn = call.value("function", AIJson::object());
            event.toolCall.id = call.value("id", "");
            event.toolCall.name = fn.value("name", "");
            event.toolCall.argumentsJson = fn.value("arguments", "");
        }
    }
    return AIResult<AIStreamEvent>::Success(std::move(event));
}

AIResult<HttpRequest> OpenAICompatibleProvider::BuildListModelsHttpRequest() const {
    if (config_.baseUrl.empty()) {
        return AIResult<HttpRequest>::Failure(MakeError(
            AIErrorCode::InvalidConfig,
            descriptor_.name,
            "Missing base URL"));
    }

    HttpRequest http;
    http.method = "GET";
    http.url = JoinUrl(config_.baseUrl, "/models");
    http.timeoutMs = config_.timeoutMs;
    if (!config_.apiKey.empty()) {
        http.headers["Authorization"] = "Bearer " + config_.apiKey;
    }
    if (!config_.organization.empty()) {
        http.headers["OpenAI-Organization"] = config_.organization;
    }
    if (!config_.projectId.empty()) {
        http.headers["OpenAI-Project"] = config_.projectId;
    }
    for (const auto& [key, value] : config_.customHeaders) {
        http.headers[key] = value;
    }
    return AIResult<HttpRequest>::Success(std::move(http));
}

AIResult<AIModelListResponse> OpenAICompatibleProvider::ParseListModelsResponse(const HttpResponse& response) const {
    if (response.httpStatus >= 400) {
        return AIResult<AIModelListResponse>::Failure(MakeError(
            ClassifyHttpStatus(response.httpStatus),
            descriptor_.name,
            response.body,
            response.httpStatus));
    }
    auto parsed = ParseJsonObject(descriptor_.name, response.body);
    if (!parsed.ok) {
        return AIResult<AIModelListResponse>::Failure(parsed.error);
    }

    AIModelListResponse out;
    out.provider = descriptor_.name;
    out.rawJson = response.body;
    for (const AIJson& item : parsed.value.value("data", AIJson::array())) {
        AIModelInfo model;
        model.id = item.value("id", "");
        model.displayName = model.id;
        model.owner = item.value("owned_by", "");
        model.createdUnix = item.value("created", static_cast<int64_t>(0));
        if (!model.id.empty()) {
            out.models.push_back(std::move(model));
        }
    }
    return AIResult<AIModelListResponse>::Success(std::move(out));
}

AIResult<HttpRequest> OpenAICompatibleProvider::BuildEmbeddingHttpRequest(const AIEmbeddingRequest& request) const {
    std::string model = ModelForRequest(config_, request.model);
    if (model.empty()) {
        return AIResult<HttpRequest>::Failure(MakeError(
            AIErrorCode::InvalidRequest,
            descriptor_.name,
            "Missing embedding model"));
    }

    AIJson body = {
        {"model", model},
        {"input", request.inputs}
    };

    HttpRequest http;
    http.url = JoinUrl(config_.baseUrl, "/embeddings");
    http.timeoutMs = config_.timeoutMs;
    http.headers["Content-Type"] = "application/json";
    if (!config_.apiKey.empty()) {
        http.headers["Authorization"] = "Bearer " + config_.apiKey;
    }
    for (const auto& [key, value] : config_.customHeaders) {
        http.headers[key] = value;
    }
    http.body = body.dump();
    return AIResult<HttpRequest>::Success(std::move(http));
}

AIResult<AIEmbeddingResponse> OpenAICompatibleProvider::ParseEmbeddingResponse(const HttpResponse& response) const {
    if (response.httpStatus >= 400) {
        return AIResult<AIEmbeddingResponse>::Failure(MakeError(
            ClassifyHttpStatus(response.httpStatus),
            descriptor_.name,
            response.body,
            response.httpStatus));
    }
    auto parsed = ParseJsonObject(descriptor_.name, response.body);
    if (!parsed.ok) {
        return AIResult<AIEmbeddingResponse>::Failure(parsed.error);
    }

    AIEmbeddingResponse out;
    out.provider = descriptor_.name;
    out.model = parsed.value.value("model", "");
    for (const AIJson& item : parsed.value.value("data", AIJson::array())) {
        AIEmbeddingVector vector;
        vector.index = item.value("index", 0);
        for (const AIJson& value : item.value("embedding", AIJson::array())) {
            vector.values.push_back(value.get<float>());
        }
        out.embeddings.push_back(std::move(vector));
    }
    const AIJson& usage = parsed.value.value("usage", AIJson::object());
    out.usage.promptTokens = usage.value("prompt_tokens", 0);
    out.usage.totalTokens = usage.value("total_tokens", out.usage.promptTokens);
    return AIResult<AIEmbeddingResponse>::Success(std::move(out));
}

} // namespace native_ai
