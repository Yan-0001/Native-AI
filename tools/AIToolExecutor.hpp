#pragma once

#include <functional>
#include <map>
#include <string>

#include "../core/AIError.hpp"
#include "../core/AIModels.hpp"

namespace native_ai {

struct AIToolResult {
    std::string toolCallId;
    std::string name;
    std::string content;
    bool ok = true;
};

class AIToolExecutor {
public:
    using Handler = std::function<AIToolResult(const AIToolCall&)>;

    void Register(std::string name, Handler handler) {
        handlers_[std::move(name)] = std::move(handler);
    }

    AIResult<AIToolResult> Execute(const AIToolCall& call) const {
        auto it = handlers_.find(call.name);
        if (it == handlers_.end()) {
            return AIResult<AIToolResult>::Failure(MakeError(
                AIErrorCode::NotFound,
                "tools",
                "Tool handler is not registered: " + call.name));
        }

        AIToolResult result = it->second(call);
        if (result.toolCallId.empty()) {
            result.toolCallId = call.id;
        }
        if (result.name.empty()) {
            result.name = call.name;
        }
        return AIResult<AIToolResult>::Success(std::move(result));
    }

private:
    std::map<std::string, Handler> handlers_;
};

inline AIMessage ToolResultToMessage(const AIToolResult& result) {
    AIMessage message = AIMessage::Text(AIRole::Tool, result.content);
    message.toolCallId = result.toolCallId;
    message.name = result.name;
    return message;
}

} // namespace native_ai
