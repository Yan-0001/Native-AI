#pragma once

#include <cstdint>
#include <map>
#include <string>
#include <utility>
#include <vector>

#include "AIRetry.hpp"

namespace native_ai {

enum class AIRole {
    System,
    User,
    Assistant,
    Tool
};

enum class AIContentType {
    Text,
    ImageUrl,
    ImageBase64,
    AudioBase64,
    FileUri
};

struct AIContentPart {
    AIContentType type = AIContentType::Text;
    std::string text;
    std::string mimeType;
    std::string data;
    std::string uri;

    static AIContentPart Text(std::string value) {
        AIContentPart part;
        part.type = AIContentType::Text;
        part.text = std::move(value);
        return part;
    }

    static AIContentPart ImageUrl(std::string url) {
        AIContentPart part;
        part.type = AIContentType::ImageUrl;
        part.uri = std::move(url);
        return part;
    }

    static AIContentPart ImageBase64(std::string mimeType, std::string data) {
        AIContentPart part;
        part.type = AIContentType::ImageBase64;
        part.mimeType = std::move(mimeType);
        part.data = std::move(data);
        return part;
    }
};

struct AIMessage {
    AIRole role = AIRole::User;
    std::vector<AIContentPart> parts;
    std::string name;
    std::string toolCallId;

    static AIMessage Text(AIRole role, std::string text) {
        AIMessage message;
        message.role = role;
        message.parts.push_back(AIContentPart::Text(std::move(text)));
        return message;
    }

    std::string Text() const {
        std::string out;
        for (const AIContentPart& part : parts) {
            if (part.type != AIContentType::Text) {
                continue;
            }
            if (!out.empty()) {
                out += "\n";
            }
            out += part.text;
        }
        return out;
    }
};

struct AIToolParameter {
    std::string name;
    std::string type;
    std::string description;
    bool required = false;
};

struct AITool {
    std::string name;
    std::string description;
    std::vector<AIToolParameter> parameters;
};

struct AIToolCall {
    std::string id;
    std::string name;
    std::string argumentsJson;
};

enum class AIResponseFormatType {
    Text,
    JsonObject,
    JsonSchema
};

struct AIResponseFormat {
    AIResponseFormatType type = AIResponseFormatType::Text;
    std::string name;
    std::string schemaJson;
    bool strict = false;
};

struct AIUsage {
    int64_t promptTokens = 0;
    int64_t completionTokens = 0;
    int64_t totalTokens = 0;
};

struct AIModelInfo {
    std::string id;
    std::string displayName;
    std::string owner;
    std::string createdAt;
    int64_t createdUnix = 0;
    std::string baseModelId;
    std::string version;
    std::string description;
    int64_t contextWindowTokens = 0;
    int64_t outputTokenLimit = 0;
    bool supportsThinking = false;
    std::vector<std::string> supportedMethods;
};

struct AIModelListResponse {
    std::string provider;
    std::vector<AIModelInfo> models;
    std::string nextPageToken;
    std::string firstId;
    std::string lastId;
    bool hasMore = false;
    std::string rawJson;
};

struct AIChatRequest {
    std::string model;
    std::vector<AIMessage> messages;
    std::vector<AITool> tools;
    AIResponseFormat responseFormat;
    int maxTokens = 0;
    double temperature = -1.0;
    std::map<std::string, std::string> metadata;
};

struct AIChatResponse {
    std::string id;
    std::string provider;
    std::string model;
    std::vector<AIMessage> messages;
    std::vector<AIToolCall> toolCalls;
    AIUsage usage;
    std::string finishReason;
    std::string rawJson;
};

enum class AIStreamEventType {
    Delta,
    ToolCallDelta,
    Usage,
    Done,
    Error
};

struct AIStreamEvent {
    AIStreamEventType type = AIStreamEventType::Delta;
    std::string delta;
    AIToolCall toolCall;
    AIUsage usage;
    std::string rawJson;
};

struct AIEmbeddingRequest {
    std::string model;
    std::vector<std::string> inputs;
};

struct AIEmbeddingVector {
    int index = 0;
    std::vector<float> values;
};

struct AIEmbeddingResponse {
    std::string provider;
    std::string model;
    std::vector<AIEmbeddingVector> embeddings;
    AIUsage usage;
};

struct AIRerankRequest {
    std::string model;
    std::string query;
    std::vector<std::string> documents;
    int topK = 0;
};

struct AIRerankResult {
    int index = 0;
    double score = 0.0;
    std::string document;
};

struct AIRerankResponse {
    std::vector<AIRerankResult> results;
};

struct AIMediaGenerationRequest {
    std::string model;
    std::string prompt;
    std::string mimeType;
    int width = 0;
    int height = 0;
    int durationSeconds = 0;
};

struct AIMediaGenerationResponse {
    std::string provider;
    std::vector<std::string> uris;
    std::vector<std::string> base64Data;
};

struct AISpeechRequest {
    std::string model;
    std::string text;
    std::string voice;
    std::string mimeType;
};

struct AISpeechResponse {
    std::string provider;
    std::string text;
    std::string audioBase64;
    std::string mimeType;
};

} // namespace native_ai
