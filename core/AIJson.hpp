#pragma once

#include <string>
#include <vector>

#include <nlohmann/json.hpp>

#include "AIError.hpp"
#include "AIModels.hpp"

namespace native_ai {

using AIJson = nlohmann::json;

inline std::string RoleToOpenAI(AIRole role) {
    switch (role) {
        case AIRole::System: return "system";
        case AIRole::User: return "user";
        case AIRole::Assistant: return "assistant";
        case AIRole::Tool: return "tool";
    }
    return "user";
}

inline std::string RoleToAnthropic(AIRole role) {
    switch (role) {
        case AIRole::Assistant: return "assistant";
        case AIRole::Tool: return "user";
        case AIRole::System:
        case AIRole::User:
            return "user";
    }
    return "user";
}

inline std::string RoleToGemini(AIRole role) {
    switch (role) {
        case AIRole::Assistant: return "model";
        case AIRole::System:
        case AIRole::User:
        case AIRole::Tool:
            return "user";
    }
    return "user";
}

inline AIRole RoleFromString(const std::string& role) {
    if (role == "assistant" || role == "model") {
        return AIRole::Assistant;
    }
    if (role == "system") {
        return AIRole::System;
    }
    if (role == "tool") {
        return AIRole::Tool;
    }
    return AIRole::User;
}

inline AIResult<AIJson> ParseJsonObject(const std::string& provider, const std::string& body) {
    AIJson parsed = AIJson::parse(body, nullptr, false);
    if (parsed.is_discarded()) {
        return AIResult<AIJson>::Failure(MakeError(
            AIErrorCode::Serialization,
            provider,
            "Invalid JSON response"));
    }
    return AIResult<AIJson>::Success(parsed);
}

inline AIJson ToolParametersToJsonSchema(const AITool& tool) {
    AIJson properties = AIJson::object();
    AIJson required = AIJson::array();
    for (const AIToolParameter& parameter : tool.parameters) {
        properties[parameter.name] = {
            {"type", parameter.type.empty() ? "string" : parameter.type},
            {"description", parameter.description}
        };
        if (parameter.required) {
            required.push_back(parameter.name);
        }
    }

    AIJson schema = {
        {"type", "object"},
        {"properties", properties}
    };
    if (!required.empty()) {
        schema["required"] = required;
    }
    return schema;
}

inline AIJson OpenAIContentPartToJson(const AIContentPart& part) {
    switch (part.type) {
        case AIContentType::Text:
            return part.text;
        case AIContentType::ImageUrl:
            return {
                {"type", "image_url"},
                {"image_url", {{"url", part.uri}}}
            };
        case AIContentType::ImageBase64:
            return {
                {"type", "image_url"},
                {"image_url", {{"url", "data:" + part.mimeType + ";base64," + part.data}}}
            };
        case AIContentType::AudioBase64:
            return {
                {"type", "input_audio"},
                {"input_audio", {{"data", part.data}, {"format", part.mimeType}}}
            };
        case AIContentType::FileUri:
            return {
                {"type", "file"},
                {"file", {{"file_id", part.uri}}}
            };
    }
    return part.text;
}

inline AIJson OpenAIMessageToJson(const AIMessage& message) {
    AIJson out = {
        {"role", RoleToOpenAI(message.role)}
    };
    if (!message.name.empty()) {
        out["name"] = message.name;
    }
    if (!message.toolCallId.empty()) {
        out["tool_call_id"] = message.toolCallId;
    }

    if (message.parts.size() == 1 && message.parts[0].type == AIContentType::Text) {
        out["content"] = message.parts[0].text;
        return out;
    }

    AIJson content = AIJson::array();
    for (const AIContentPart& part : message.parts) {
        if (part.type == AIContentType::Text) {
            content.push_back({{"type", "text"}, {"text", part.text}});
        } else {
            content.push_back(OpenAIContentPartToJson(part));
        }
    }
    out["content"] = content;
    return out;
}

inline AIJson OpenAIToolToJson(const AITool& tool) {
    return {
        {"type", "function"},
        {"function", {
            {"name", tool.name},
            {"description", tool.description},
            {"parameters", ToolParametersToJsonSchema(tool)}
        }}
    };
}

inline AIJson StructuredOutputToOpenAI(const AIResponseFormat& format) {
    switch (format.type) {
        case AIResponseFormatType::Text:
            return nullptr;
        case AIResponseFormatType::JsonObject:
            return {{"type", "json_object"}};
        case AIResponseFormatType::JsonSchema: {
            AIJson schema = AIJson::parse(format.schemaJson, nullptr, false);
            if (schema.is_discarded()) {
                schema = AIJson::object();
            }
            return {
                {"type", "json_schema"},
                {"json_schema", {
                    {"name", format.name.empty() ? "structured_output" : format.name},
                    {"strict", format.strict},
                    {"schema", schema}
                }}
            };
        }
    }
    return nullptr;
}

inline AIMessage TextAssistantMessage(std::string text) {
    return AIMessage::Text(AIRole::Assistant, std::move(text));
}

} // namespace native_ai
