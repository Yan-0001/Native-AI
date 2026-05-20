#include "../core/AI.hpp"

using namespace native_ai;

AIChatRequest MakeStructuredRequest() {
    AIChatRequest request;
    request.model = "example-chat-model";
    request.messages.push_back(AIMessage::Text(AIRole::User, "Return city weather as JSON."));
    request.responseFormat.type = AIResponseFormatType::JsonSchema;
    request.responseFormat.name = "weather_result";
    request.responseFormat.strict = true;
    request.responseFormat.schemaJson =
        R"({"type":"object","properties":{"city":{"type":"string"},"forecast":{"type":"string"}},"required":["city","forecast"]})";
    return request;
}
