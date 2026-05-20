#include "../core/AI.hpp"

#include <iostream>

using namespace native_ai;

int main() {
    AITool weather;
    weather.name = "get_weather";
    weather.description = "Returns weather by city.";
    weather.parameters.push_back({"city", "string", "City name", true});

    AIToolExecutor executor;
    executor.Register("get_weather", [](const AIToolCall& call) {
        AIToolResult result;
        result.toolCallId = call.id;
        result.name = call.name;
        result.content = R"({"city":"Jakarta","forecast":"clear"})";
        return result;
    });

    AIChatRequest request;
    request.model = "example-chat-model";
    request.messages.push_back(AIMessage::Text(AIRole::User, "What is the weather in Jakarta?"));
    request.tools.push_back(weather);

    AIToolCall call;
    call.id = "call_1";
    call.name = "get_weather";
    call.argumentsJson = R"({"city":"Jakarta"})";

    auto result = executor.Execute(call);
    if (!result.ok) {
        std::cerr << result.error.message << '\n';
        return 1;
    }

    request.messages.push_back(ToolResultToMessage(result.value));
    std::cout << request.messages.back().Text() << '\n';
    return 0;
}
