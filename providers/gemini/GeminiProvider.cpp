#include "GeminiProvider.hpp"

#include "../../core/AIProviderRegistry.hpp"
#include "../openai_compatible/OpenAICompatibleProvider.hpp"

#include <algorithm>
#include <cctype>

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

AIJson GeminiPartToJson(const AIContentPart& part) {
    switch (part.type) {
        case AIContentType::Text:
            return {{"text", part.text}};
        case AIContentType::ImageUrl:
        case AIContentType::FileUri:
            return {{"fileData", {{"mimeType", part.mimeType}, {"fileUri", part.uri}}}};
        case AIContentType::ImageBase64:
        case AIContentType::AudioBase64:
            return {{"inlineData", {{"mimeType", part.mimeType}, {"data", part.data}}}};
    }
    return {{"text", part.text}};
}

AIJson GeminiToolToJson(const AITool& tool) {
    AIJson properties = AIJson::object();
    AIJson required = AIJson::array();
    for (const AIToolParameter& parameter : tool.parameters) {
        std::string type = parameter.type.empty() ? "STRING" : parameter.type;
        std::transform(type.begin(), type.end(), type.begin(), [](unsigned char c) {
            return static_cast<char>(std::toupper(c));
        });
        properties[parameter.name] = {
            {"type", type},
            {"description", parameter.description}
        };
        if (parameter.required) {
            required.push_back(parameter.name);
        }
    }

    AIJson parameters = {
        {"type", "OBJECT"},
        {"properties", properties}
    };
    if (!required.empty()) {
        parameters["required"] = required;
    }

    return {
        {"name", tool.name},
        {"description", tool.description},
        {"parameters", parameters}
    };
}

void AppendGeminiResponseTextAndTools(const AIJson& content, AIChatResponse& out) {
    AIMessage assistant;
    assistant.role = AIRole::Assistant;
    for (const AIJson& part : content.value("parts", AIJson::array())) {
        if (part.contains("text") && part["text"].is_string()) {
            assistant.parts.push_back(AIContentPart::Text(part["text"].get<std::string>()));
        } else if (part.contains("functionCall")) {
            const AIJson& fn = part["functionCall"];
            AIToolCall call;
            call.name = fn.value("name", "");
            call.argumentsJson = fn.value("args", AIJson::object()).dump();
            out.toolCalls.push_back(std::move(call));
        }
    }
    if (!assistant.parts.empty()) {
        out.messages.push_back(std::move(assistant));
    }
}

} // namespace

GeminiProvider::GeminiProvider(AIProviderConfig config)
    : config_(std::move(config)) {
    descriptor_.name = AIProviderRegistry::NormalizeName(config_.providerName.empty() ? "google" : config_.providerName);
    descriptor_.displayName = descriptor_.name;
    descriptor_.category = "frontier";
    descriptor_.adapterKind = "gemini-generate-content";
    descriptor_.envPrefix = "AI_" + descriptor_.name;
    descriptor_.capabilities = GeminiCapabilities();
}

const AIProviderDescriptor& GeminiProvider::Descriptor() const {
    return descriptor_;
}

const AIProviderConfig& GeminiProvider::Config() const {
    return config_;
}

AIResult<HttpRequest> GeminiProvider::BuildChatHttpRequest(const AIChatRequest& request, bool stream) const {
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
        {"contents", AIJson::array()}
    };
    std::string systemText;
    for (const AIMessage& message : request.messages) {
        if (message.role == AIRole::System) {
            if (!systemText.empty()) {
                systemText += "\n";
            }
            systemText += message.Text();
            continue;
        }

        AIJson content = {
            {"role", RoleToGemini(message.role)},
            {"parts", AIJson::array()}
        };
        for (const AIContentPart& part : message.parts) {
            content["parts"].push_back(GeminiPartToJson(part));
        }
        body["contents"].push_back(content);
    }
    if (!systemText.empty()) {
        body["systemInstruction"] = {
            {"parts", AIJson::array({AIJson{{"text", systemText}}})}
        };
    }

    AIJson generationConfig = AIJson::object();
    if (request.maxTokens > 0) {
        generationConfig["maxOutputTokens"] = request.maxTokens;
    }
    if (request.temperature >= 0.0) {
        generationConfig["temperature"] = request.temperature;
    }
    if (request.responseFormat.type != AIResponseFormatType::Text) {
        generationConfig["responseMimeType"] = "application/json";
        if (request.responseFormat.type == AIResponseFormatType::JsonSchema && !request.responseFormat.schemaJson.empty()) {
            AIJson schema = AIJson::parse(request.responseFormat.schemaJson, nullptr, false);
            if (!schema.is_discarded()) {
                generationConfig["responseSchema"] = schema;
            }
        }
    }
    if (!generationConfig.empty()) {
        body["generationConfig"] = generationConfig;
    }

    if (!request.tools.empty()) {
        AIJson functionDeclarations = AIJson::array();
        for (const AITool& tool : request.tools) {
            functionDeclarations.push_back(GeminiToolToJson(tool));
        }
        body["tools"] = AIJson::array({AIJson{{"functionDeclarations", functionDeclarations}}});
    }

    std::string path = "/models/" + model + (stream ? ":streamGenerateContent?alt=sse" : ":generateContent");
    if (!config_.apiKey.empty()) {
        path += (path.find('?') == std::string::npos) ? "?key=" : "&key=";
        path += config_.apiKey;
    }

    HttpRequest http;
    http.url = JoinUrl(config_.baseUrl, path);
    http.timeoutMs = config_.timeoutMs;
    http.headers["Content-Type"] = "application/json";
    if (!config_.apiKey.empty() && descriptor_.name == "vertexai") {
        http.headers["Authorization"] = "Bearer " + config_.apiKey;
    }
    for (const auto& [key, value] : config_.customHeaders) {
        http.headers[key] = value;
    }
    http.body = body.dump();
    return AIResult<HttpRequest>::Success(std::move(http));
}

AIResult<AIChatResponse> GeminiProvider::ParseChatResponse(const HttpResponse& response) const {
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
    out.rawJson = response.body;
    const AIJson& candidates = parsed.value.value("candidates", AIJson::array());
    if (!candidates.empty()) {
        out.finishReason = candidates[0].value("finishReason", "");
        AppendGeminiResponseTextAndTools(candidates[0].value("content", AIJson::object()), out);
    }

    const AIJson& usage = parsed.value.value("usageMetadata", AIJson::object());
    out.usage.promptTokens = usage.value("promptTokenCount", 0);
    out.usage.completionTokens = usage.value("candidatesTokenCount", 0);
    out.usage.totalTokens = usage.value("totalTokenCount", out.usage.promptTokens + out.usage.completionTokens);
    return AIResult<AIChatResponse>::Success(std::move(out));
}

AIResult<AIStreamEvent> GeminiProvider::ParseStreamEvent(const std::string& eventLine) const {
    std::string payload = StripSsePrefix(eventLine);
    if (payload.empty()) {
        return AIResult<AIStreamEvent>::Failure(MakeError(
            AIErrorCode::Serialization,
            descriptor_.name,
            "Empty stream event"));
    }

    HttpResponse response;
    response.httpStatus = 200;
    response.body = payload;
    auto parsed = ParseChatResponse(response);
    if (!parsed.ok) {
        return AIResult<AIStreamEvent>::Failure(parsed.error);
    }

    AIStreamEvent event;
    event.rawJson = payload;
    if (!parsed.value.messages.empty()) {
        event.type = AIStreamEventType::Delta;
        event.delta = parsed.value.messages[0].Text();
    }
    if (!parsed.value.toolCalls.empty()) {
        event.type = AIStreamEventType::ToolCallDelta;
        event.toolCall = parsed.value.toolCalls[0];
    }
    if (parsed.value.finishReason == "STOP") {
        event.type = event.delta.empty() && event.toolCall.name.empty()
            ? AIStreamEventType::Done
            : event.type;
    }
    event.usage = parsed.value.usage;
    return AIResult<AIStreamEvent>::Success(std::move(event));
}

AIResult<HttpRequest> GeminiProvider::BuildEmbeddingHttpRequest(const AIEmbeddingRequest& request) const {
    std::string model = request.model.empty() ? config_.defaultModel : request.model;
    if (model.empty()) {
        return AIResult<HttpRequest>::Failure(MakeError(
            AIErrorCode::InvalidRequest,
            descriptor_.name,
            "Missing embedding model"));
    }

    AIJson body = {
        {"model", "models/" + model},
        {"content", {{"parts", AIJson::array()}}}
    };
    if (!request.inputs.empty()) {
        body["content"]["parts"].push_back({{"text", request.inputs[0]}});
    }

    std::string path = "/models/" + model + ":embedContent";
    if (!config_.apiKey.empty()) {
        path += "?key=" + config_.apiKey;
    }

    HttpRequest http;
    http.url = JoinUrl(config_.baseUrl, path);
    http.timeoutMs = config_.timeoutMs;
    http.headers["Content-Type"] = "application/json";
    http.body = body.dump();
    return AIResult<HttpRequest>::Success(std::move(http));
}

AIResult<AIEmbeddingResponse> GeminiProvider::ParseEmbeddingResponse(const HttpResponse& response) const {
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
    AIEmbeddingVector vector;
    for (const AIJson& value : parsed.value.value("embedding", AIJson::object()).value("values", AIJson::array())) {
        vector.values.push_back(value.get<float>());
    }
    if (!vector.values.empty()) {
        out.embeddings.push_back(std::move(vector));
    }
    return AIResult<AIEmbeddingResponse>::Success(std::move(out));
}

AIResult<HttpRequest> GeminiProvider::BuildListModelsHttpRequest() const {
    if (config_.baseUrl.empty()) {
        return AIResult<HttpRequest>::Failure(MakeError(
            AIErrorCode::InvalidConfig,
            descriptor_.name,
            "Missing base URL"));
    }

    std::string path = "/models";
    if (!config_.apiKey.empty() && descriptor_.name != "vertexai") {
        path += "?key=" + config_.apiKey;
    }

    HttpRequest http;
    http.method = "GET";
    http.url = JoinUrl(config_.baseUrl, path);
    http.timeoutMs = config_.timeoutMs;
    if (!config_.apiKey.empty() && descriptor_.name == "vertexai") {
        http.headers["Authorization"] = "Bearer " + config_.apiKey;
    }
    for (const auto& [key, value] : config_.customHeaders) {
        http.headers[key] = value;
    }
    return AIResult<HttpRequest>::Success(std::move(http));
}

AIResult<AIModelListResponse> GeminiProvider::ParseListModelsResponse(const HttpResponse& response) const {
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
    out.nextPageToken = parsed.value.value("nextPageToken", "");
    out.hasMore = !out.nextPageToken.empty();
    for (const AIJson& item : parsed.value.value("models", AIJson::array())) {
        AIModelInfo model;
        model.id = item.value("name", "");
        model.displayName = item.value("displayName", model.id);
        model.baseModelId = item.value("baseModelId", "");
        model.version = item.value("version", "");
        model.description = item.value("description", "");
        model.contextWindowTokens = item.value("inputTokenLimit", static_cast<int64_t>(0));
        model.outputTokenLimit = item.value("outputTokenLimit", static_cast<int64_t>(0));
        model.supportsThinking = item.value("thinking", false);
        for (const AIJson& method : item.value("supportedGenerationMethods", AIJson::array())) {
            if (method.is_string()) {
                model.supportedMethods.push_back(method.get<std::string>());
            }
        }
        if (!model.id.empty()) {
            out.models.push_back(std::move(model));
        }
    }
    return AIResult<AIModelListResponse>::Success(std::move(out));
}

} // namespace native_ai
