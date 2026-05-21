#include "AnthropicProvider.hpp"

#include "../../core/AIProviderRegistry.hpp"
#include "../openai_compatible/OpenAICompatibleProvider.hpp"

namespace native_ai {
namespace {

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

AIJson AnthropicContentPartToJson(const AIContentPart& part) {
    switch (part.type) {
        case AIContentType::Text:
            return {{"type", "text"}, {"text", part.text}};
        case AIContentType::ImageUrl:
            return {
                {"type", "image"},
                {"source", {{"type", "url"}, {"url", part.uri}}}
            };
        case AIContentType::ImageBase64:
            return {
                {"type", "image"},
                {"source", {
                    {"type", "base64"},
                    {"media_type", part.mimeType},
                    {"data", part.data}
                }}
            };
        case AIContentType::AudioBase64:
        case AIContentType::FileUri:
            return {{"type", "text"}, {"text", part.text}};
    }
    return {{"type", "text"}, {"text", part.text}};
}

AIJson AnthropicToolToJson(const AITool& tool) {
    return {
        {"name", tool.name},
        {"description", tool.description},
        {"input_schema", ToolParametersToJsonSchema(tool)}
    };
}

} // namespace

AnthropicProvider::AnthropicProvider(AIProviderConfig config)
    : config_(std::move(config)) {
    descriptor_.name = AIProviderRegistry::NormalizeName(config_.providerName.empty() ? "anthropic" : config_.providerName);
    descriptor_.displayName = descriptor_.name;
    descriptor_.category = "frontier";
    descriptor_.adapterKind = "anthropic-messages";
    descriptor_.envPrefix = "AI_" + descriptor_.name;
    descriptor_.capabilities = AnthropicCapabilities();
}

const AIProviderDescriptor& AnthropicProvider::Descriptor() const {
    return descriptor_;
}

const AIProviderConfig& AnthropicProvider::Config() const {
    return config_;
}

AIResult<HttpRequest> AnthropicProvider::BuildChatHttpRequest(const AIChatRequest& request, bool stream) const {
    std::string model = request.model.empty() ? config_.defaultModel : request.model;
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
        {"max_tokens", request.maxTokens > 0 ? request.maxTokens : 1024},
        {"messages", AIJson::array()},
        {"stream", stream}
    };
    if (request.temperature >= 0.0) {
        body["temperature"] = request.temperature;
    }

    std::string systemText;
    for (const AIMessage& message : request.messages) {
        if (message.role == AIRole::System) {
            if (!systemText.empty()) {
                systemText += "\n";
            }
            systemText += message.Text();
            continue;
        }

        AIJson out = {
            {"role", RoleToAnthropic(message.role)},
            {"content", AIJson::array()}
        };
        if (message.role == AIRole::Tool) {
            out["content"].push_back({
                {"type", "tool_result"},
                {"tool_use_id", message.toolCallId},
                {"content", message.Text()}
            });
        } else {
            for (const AIContentPart& part : message.parts) {
                out["content"].push_back(AnthropicContentPartToJson(part));
            }
        }
        body["messages"].push_back(out);
    }

    if (!systemText.empty()) {
        body["system"] = systemText;
    }

    if (!request.tools.empty()) {
        body["tools"] = AIJson::array();
        for (const AITool& tool : request.tools) {
            body["tools"].push_back(AnthropicToolToJson(tool));
        }
    }

    if (request.responseFormat.type != AIResponseFormatType::Text) {
        std::string instruction = "Return only valid JSON";
        if (!request.responseFormat.schemaJson.empty()) {
            instruction += " matching this JSON schema: " + request.responseFormat.schemaJson;
        }
        if (body.contains("system")) {
            body["system"] = body["system"].get<std::string>() + "\n" + instruction;
        } else {
            body["system"] = instruction;
        }
    }

    HttpRequest http;
    http.url = JoinUrl(config_.baseUrl, "/v1/messages");
    http.timeoutMs = config_.timeoutMs;
    http.headers["Content-Type"] = "application/json";
    http.headers["anthropic-version"] = config_.apiVersion.empty() ? "2023-06-01" : config_.apiVersion;
    if (!config_.apiKey.empty()) {
        http.headers["x-api-key"] = config_.apiKey;
    }
    for (const auto& [key, value] : config_.customHeaders) {
        http.headers[key] = value;
    }
    http.body = body.dump();
    return AIResult<HttpRequest>::Success(std::move(http));
}

AIResult<AIChatResponse> AnthropicProvider::ParseChatResponse(const HttpResponse& response) const {
    if (response.httpStatus >= 400) {
        return AIResult<AIChatResponse>::Failure(MakeError(
            ClassifyHttpStatus(response.httpStatus),
            descriptor_.name,
            response.body,
            response.httpStatus));
    }

    auto parsed = ParseJsonObject(descriptor_.name, response.body);
    if (!parsed.ok) {
        return AIResult<AIChatResponse>::Failure(parsed.error);
    }

    AIChatResponse out;
    out.provider = descriptor_.name;
    out.id = parsed.value.value("id", "");
    out.model = parsed.value.value("model", "");
    out.finishReason = parsed.value.value("stop_reason", "");
    out.rawJson = response.body;

    AIMessage assistant;
    assistant.role = AIRole::Assistant;
    for (const AIJson& block : parsed.value.value("content", AIJson::array())) {
        std::string type = block.value("type", "");
        if (type == "text") {
            assistant.parts.push_back(AIContentPart::Text(block.value("text", "")));
        } else if (type == "tool_use") {
            AIToolCall call;
            call.id = block.value("id", "");
            call.name = block.value("name", "");
            call.argumentsJson = block.value("input", AIJson::object()).dump();
            out.toolCalls.push_back(std::move(call));
        }
    }
    if (!assistant.parts.empty()) {
        out.messages.push_back(std::move(assistant));
    }

    const AIJson& usage = parsed.value.value("usage", AIJson::object());
    out.usage.promptTokens = usage.value("input_tokens", 0);
    out.usage.completionTokens = usage.value("output_tokens", 0);
    out.usage.totalTokens = out.usage.promptTokens + out.usage.completionTokens;
    return AIResult<AIChatResponse>::Success(std::move(out));
}

AIResult<AIStreamEvent> AnthropicProvider::ParseStreamEvent(const std::string& eventLine) const {
    std::string payload = StripSsePrefix(eventLine);
    if (payload.empty()) {
        return AIResult<AIStreamEvent>::Failure(MakeError(
            AIErrorCode::Serialization,
            descriptor_.name,
            "Empty stream event"));
    }

    auto parsed = ParseJsonObject(descriptor_.name, payload);
    if (!parsed.ok) {
        return AIResult<AIStreamEvent>::Failure(parsed.error);
    }

    AIStreamEvent event;
    event.rawJson = payload;
    std::string type = parsed.value.value("type", "");
    if (type == "content_block_delta") {
        const AIJson& delta = parsed.value.value("delta", AIJson::object());
        if (delta.value("type", "") == "text_delta") {
            event.type = AIStreamEventType::Delta;
            event.delta = delta.value("text", "");
        } else if (delta.value("type", "") == "input_json_delta") {
            event.type = AIStreamEventType::ToolCallDelta;
            event.toolCall.argumentsJson = delta.value("partial_json", "");
        }
    } else if (type == "message_delta") {
        const AIJson& usage = parsed.value.value("usage", AIJson::object());
        event.type = AIStreamEventType::Usage;
        event.usage.completionTokens = usage.value("output_tokens", 0);
    } else if (type == "message_stop") {
        event.type = AIStreamEventType::Done;
    }
    return AIResult<AIStreamEvent>::Success(std::move(event));
}

AIResult<HttpRequest> AnthropicProvider::BuildListModelsHttpRequest() const {
    if (config_.baseUrl.empty()) {
        return AIResult<HttpRequest>::Failure(MakeError(
            AIErrorCode::InvalidConfig,
            descriptor_.name,
            "Missing base URL"));
    }

    HttpRequest http;
    http.method = "GET";
    http.url = JoinUrl(config_.baseUrl, "/v1/models");
    http.timeoutMs = config_.timeoutMs;
    http.headers["anthropic-version"] = config_.apiVersion.empty() ? "2023-06-01" : config_.apiVersion;
    if (!config_.apiKey.empty()) {
        http.headers["x-api-key"] = config_.apiKey;
    }
    for (const auto& [key, value] : config_.customHeaders) {
        http.headers[key] = value;
    }
    return AIResult<HttpRequest>::Success(std::move(http));
}

AIResult<AIModelListResponse> AnthropicProvider::ParseListModelsResponse(const HttpResponse& response) const {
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
    out.firstId = parsed.value.value("first_id", "");
    out.lastId = parsed.value.value("last_id", "");
    out.hasMore = parsed.value.value("has_more", false);
    for (const AIJson& item : parsed.value.value("data", AIJson::array())) {
        AIModelInfo model;
        model.id = item.value("id", "");
        model.displayName = item.value("display_name", model.id);
        model.createdAt = item.value("created_at", "");
        model.owner = "anthropic";
        if (!model.id.empty()) {
            out.models.push_back(std::move(model));
        }
    }
    return AIResult<AIModelListResponse>::Success(std::move(out));
}

} // namespace native_ai
