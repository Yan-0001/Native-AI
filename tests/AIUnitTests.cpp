#include "../core/AI.hpp"

#include <cstdlib>
#include <iostream>
#include <memory>
#include <string>
#include <vector>

namespace {

using native_ai::AIChatRequest;
using native_ai::AIConfigLoader;
using native_ai::AIContentPart;
using native_ai::AIMessage;
using native_ai::AIProviderCatalog;
using native_ai::AIProviderConfig;
using native_ai::AIProviderRegistry;
using native_ai::AIRetryPolicy;
using native_ai::AIRole;
using native_ai::AITool;
using native_ai::AIToolParameter;
using native_ai::AnthropicProvider;
using native_ai::GeminiProvider;
using native_ai::AIClient;
using native_ai::AIResult;
using native_ai::HttpResponse;
using native_ai::HttpRequest;
using native_ai::IAIHttpClient;
using native_ai::OpenAICompatibleProvider;

int gFailures = 0;

void Expect(bool condition, const char* message) {
    if (!condition) {
        std::cerr << "FAIL: " << message << '\n';
        ++gFailures;
    }
}

AIChatRequest MakeChatRequest() {
    AITool weatherTool;
    weatherTool.name = "get_weather";
    weatherTool.description = "Read weather by city.";
    weatherTool.parameters.push_back(AIToolParameter{
        "city",
        "string",
        "City name",
        true
    });

    AIChatRequest request;
    request.model = "unit-model";
    request.messages.push_back(AIMessage::Text(AIRole::System, "Be concise."));
    request.messages.push_back(AIMessage::Text(AIRole::User, "Weather in Jakarta?"));
    request.tools.push_back(weatherTool);
    request.responseFormat.type = native_ai::AIResponseFormatType::JsonSchema;
    request.responseFormat.name = "weather_result";
    request.responseFormat.schemaJson = R"({"type":"object","properties":{"city":{"type":"string"}},"required":["city"]})";
    request.maxTokens = 128;
    request.temperature = 0.25;
    return request;
}

class FakeHttpClient : public IAIHttpClient {
public:
    explicit FakeHttpClient(HttpResponse response)
        : response_(std::move(response)) {
    }

    AIResult<HttpResponse> Execute(const HttpRequest& request) override {
        lastRequest = request;
        return AIResult<HttpResponse>::Success(response_);
    }

    HttpRequest lastRequest;

private:
    HttpResponse response_;
};

void TestProviderCatalogRegistersRequiredNames() {
    AIProviderRegistry registry;
    AIProviderCatalog::RegisterDefaults(registry);

    std::vector<std::string> required = {
        "openai", "anthropic", "google", "vertexai", "openrouter", "xai",
        "deepseek", "moonshot", "qwen", "minimax", "mistral", "cohere",
        "meta", "azure-openai", "bedrock", "huggingface", "together",
        "fireworks", "groq", "perplexity", "ollama", "baidu", "tencent",
        "zhipu", "oneai", "doubao", "watsonx", "cloudflare", "replicate",
        "deepinfra", "siliconflow", "nvidia", "cerebras", "sambanova",
        "databricks", "snowflake", "oracle", "litellm", "portkey",
        "vercel-ai-gateway", "lmstudio", "llamacpp", "vllm", "tgi",
        "localai", "voyage", "jina", "nomic", "tavily", "exa", "you",
        "assemblyai", "deepgram", "elevenlabs", "cartesia", "playht",
        "stability", "blackforest", "runway", "luma", "pika", "ideogram",
        "leonardo", "recraft", "suno", "udio"
    };

    for (const std::string& name : required) {
        Expect(registry.HasProvider(name), name.c_str());
    }

    auto names = registry.ListProviderNames();
    Expect(names.size() >= required.size(), "catalog should contain at least the required provider aliases");
}

void TestOpenAICompatibleChatRequestAndResponse() {
    AIProviderConfig config;
    config.providerName = "openai";
    config.baseUrl = "https://unit.test/v1";
    config.apiKey = "secret-token";
    config.organization = "org-unit";

    OpenAICompatibleProvider provider(config);
    auto built = provider.BuildChatHttpRequest(MakeChatRequest(), false);
    Expect(built.ok, "OpenAI-compatible request should build");
    Expect(built.value.url == "https://unit.test/v1/chat/completions", "OpenAI-compatible URL should use configured base URL");
    Expect(built.value.headers.at("Authorization") == "Bearer secret-token", "OpenAI-compatible auth header should use bearer token");
    Expect(built.value.headers.at("OpenAI-Organization") == "org-unit", "OpenAI organization header should be included when configured");
    Expect(built.value.body.find("\"tools\"") != std::string::npos, "OpenAI-compatible body should include tools");
    Expect(built.value.body.find("\"response_format\"") != std::string::npos, "OpenAI-compatible body should include structured output");
    Expect(built.value.body.find("\"stream\":false") != std::string::npos, "OpenAI-compatible body should disable streaming when requested");

    HttpResponse response;
    response.httpStatus = 200;
    response.body = R"({"id":"chatcmpl_unit","model":"unit-model","choices":[{"message":{"role":"assistant","content":"Clear sky","tool_calls":[{"id":"call_1","type":"function","function":{"name":"get_weather","arguments":"{\"city\":\"Jakarta\"}"}}]},"finish_reason":"tool_calls"}],"usage":{"prompt_tokens":11,"completion_tokens":7,"total_tokens":18}})";

    auto parsed = provider.ParseChatResponse(response);
    Expect(parsed.ok, "OpenAI-compatible response should parse");
    Expect(parsed.value.id == "chatcmpl_unit", "OpenAI-compatible response id should parse");
    Expect(parsed.value.messages.size() == 1, "OpenAI-compatible assistant message should parse");
    Expect(parsed.value.messages[0].Text() == "Clear sky", "OpenAI-compatible assistant text should parse");
    Expect(parsed.value.toolCalls.size() == 1, "OpenAI-compatible tool call should parse");
    Expect(parsed.value.usage.totalTokens == 18, "OpenAI-compatible usage should parse");

    auto chunk = provider.ParseStreamEvent("data: {\"choices\":[{\"delta\":{\"content\":\"Hi\"}}]}");
    Expect(chunk.ok, "OpenAI-compatible stream chunk should parse");
    Expect(chunk.value.delta == "Hi", "OpenAI-compatible stream text delta should parse");
}

void TestAnthropicChatRequestAndResponse() {
    AIProviderConfig config;
    config.providerName = "anthropic";
    config.baseUrl = "https://unit.anthropic";
    config.apiKey = "anthropic-key";
    config.apiVersion = "2023-06-01";

    AnthropicProvider provider(config);
    auto built = provider.BuildChatHttpRequest(MakeChatRequest(), true);
    Expect(built.ok, "Anthropic request should build");
    Expect(built.value.url == "https://unit.anthropic/v1/messages", "Anthropic URL should target messages endpoint");
    Expect(built.value.headers.at("x-api-key") == "anthropic-key", "Anthropic auth header should use x-api-key");
    Expect(built.value.headers.at("anthropic-version") == "2023-06-01", "Anthropic version header should be included");
    Expect(built.value.body.find("Be concise.") != std::string::npos, "Anthropic body should preserve lifted system message");
    Expect(built.value.body.find("\"stream\":true") != std::string::npos, "Anthropic body should enable streaming when requested");
    Expect(built.value.body.find("\"tools\"") != std::string::npos, "Anthropic body should include tools");

    HttpResponse response;
    response.httpStatus = 200;
    response.body = R"({"id":"msg_unit","type":"message","role":"assistant","content":[{"type":"text","text":"Done"},{"type":"tool_use","id":"toolu_1","name":"get_weather","input":{"city":"Jakarta"}}],"model":"unit-model","stop_reason":"tool_use","usage":{"input_tokens":5,"output_tokens":6}})";

    auto parsed = provider.ParseChatResponse(response);
    Expect(parsed.ok, "Anthropic response should parse");
    Expect(parsed.value.id == "msg_unit", "Anthropic response id should parse");
    Expect(parsed.value.messages[0].Text() == "Done", "Anthropic text block should parse");
    Expect(parsed.value.toolCalls.size() == 1, "Anthropic tool_use block should parse");
    Expect(parsed.value.usage.totalTokens == 11, "Anthropic usage should be summed");
}

void TestGeminiChatRequestAndResponse() {
    AIProviderConfig config;
    config.providerName = "google";
    config.baseUrl = "https://unit.gemini/v1beta";
    config.apiKey = "gemini-key";

    GeminiProvider provider(config);
    auto built = provider.BuildChatHttpRequest(MakeChatRequest(), false);
    Expect(built.ok, "Gemini request should build");
    Expect(built.value.url == "https://unit.gemini/v1beta/models/unit-model:generateContent?key=gemini-key", "Gemini URL should target generateContent");
    Expect(built.value.body.find("\"systemInstruction\"") != std::string::npos, "Gemini body should include system instruction");
    Expect(built.value.body.find("\"tools\"") != std::string::npos, "Gemini body should include function declarations");
    Expect(built.value.body.find("\"responseMimeType\":\"application/json\"") != std::string::npos, "Gemini body should request JSON mode");

    HttpResponse response;
    response.httpStatus = 200;
    response.body = R"({"candidates":[{"content":{"role":"model","parts":[{"text":"Gemini answer"},{"functionCall":{"name":"get_weather","args":{"city":"Jakarta"}}}]},"finishReason":"STOP"}],"usageMetadata":{"promptTokenCount":4,"candidatesTokenCount":5,"totalTokenCount":9}})";

    auto parsed = provider.ParseChatResponse(response);
    Expect(parsed.ok, "Gemini response should parse");
    Expect(parsed.value.messages.size() == 1, "Gemini assistant message should parse");
    Expect(parsed.value.messages[0].Text() == "Gemini answer", "Gemini text part should parse");
    Expect(parsed.value.toolCalls.size() == 1, "Gemini functionCall should parse");
    Expect(parsed.value.usage.totalTokens == 9, "Gemini token usage should parse");
}

void TestProviderModelListing() {
    AIProviderConfig openaiConfig;
    openaiConfig.providerName = "openai";
    openaiConfig.baseUrl = "https://unit.openai/v1";
    openaiConfig.apiKey = "openai-key";
    openaiConfig.organization = "org-unit";

    OpenAICompatibleProvider openai(openaiConfig);
    auto openaiRequest = openai.BuildListModelsHttpRequest();
    Expect(openaiRequest.ok, "OpenAI-compatible model list request should build");
    Expect(openaiRequest.value.method == "GET", "OpenAI-compatible model list request should use GET");
    Expect(openaiRequest.value.url == "https://unit.openai/v1/models", "OpenAI-compatible model list URL should target models endpoint");
    Expect(openaiRequest.value.headers.at("Authorization") == "Bearer openai-key", "OpenAI-compatible model list should include bearer token");
    Expect(openaiRequest.value.headers.at("OpenAI-Organization") == "org-unit", "OpenAI-compatible model list should include organization header");
    Expect(openaiRequest.value.body.empty(), "OpenAI-compatible model list request should have no body");

    HttpResponse openaiResponse;
    openaiResponse.httpStatus = 200;
    openaiResponse.body = R"({"object":"list","data":[{"id":"model-a","object":"model","created":1686935002,"owned_by":"openai"}]})";
    auto openaiModels = openai.ParseListModelsResponse(openaiResponse);
    Expect(openaiModels.ok, "OpenAI-compatible model list response should parse");
    Expect(openaiModels.value.models.size() == 1, "OpenAI-compatible model list should parse one model");
    Expect(openaiModels.value.models[0].id == "model-a", "OpenAI-compatible model id should parse");
    Expect(openaiModels.value.models[0].owner == "openai", "OpenAI-compatible model owner should parse");
    Expect(openaiModels.value.models[0].createdUnix == 1686935002, "OpenAI-compatible model created timestamp should parse");

    AIProviderConfig anthropicConfig;
    anthropicConfig.providerName = "anthropic";
    anthropicConfig.baseUrl = "https://api.anthropic.com";
    anthropicConfig.apiKey = "anthropic-key";
    anthropicConfig.apiVersion = "2023-06-01";

    AnthropicProvider anthropic(anthropicConfig);
    auto anthropicRequest = anthropic.BuildListModelsHttpRequest();
    Expect(anthropicRequest.ok, "Anthropic model list request should build");
    Expect(anthropicRequest.value.method == "GET", "Anthropic model list request should use GET");
    Expect(anthropicRequest.value.url == "https://api.anthropic.com/v1/models", "Anthropic model list URL should target models endpoint");
    Expect(anthropicRequest.value.headers.at("x-api-key") == "anthropic-key", "Anthropic model list should include API key header");
    Expect(anthropicRequest.value.headers.at("anthropic-version") == "2023-06-01", "Anthropic model list should include version header");

    HttpResponse anthropicResponse;
    anthropicResponse.httpStatus = 200;
    anthropicResponse.body = R"({"data":[{"created_at":"2025-02-19T00:00:00Z","display_name":"Claude Sonnet 4","id":"claude-sonnet-4-20250514","type":"model"}],"first_id":"claude-sonnet-4-20250514","has_more":false,"last_id":"claude-sonnet-4-20250514"})";
    auto anthropicModels = anthropic.ParseListModelsResponse(anthropicResponse);
    Expect(anthropicModels.ok, "Anthropic model list response should parse");
    Expect(anthropicModels.value.models.size() == 1, "Anthropic model list should parse one model");
    Expect(anthropicModels.value.models[0].id == "claude-sonnet-4-20250514", "Anthropic model id should parse");
    Expect(anthropicModels.value.models[0].displayName == "Claude Sonnet 4", "Anthropic display name should parse");
    Expect(anthropicModels.value.models[0].createdAt == "2025-02-19T00:00:00Z", "Anthropic created_at should parse");
    Expect(!anthropicModels.value.hasMore, "Anthropic pagination flag should parse");

    AIProviderConfig geminiConfig;
    geminiConfig.providerName = "google";
    geminiConfig.baseUrl = "https://generativelanguage.googleapis.com/v1beta";
    geminiConfig.apiKey = "gemini-key";

    GeminiProvider gemini(geminiConfig);
    auto geminiRequest = gemini.BuildListModelsHttpRequest();
    Expect(geminiRequest.ok, "Gemini model list request should build");
    Expect(geminiRequest.value.method == "GET", "Gemini model list request should use GET");
    Expect(geminiRequest.value.url == "https://generativelanguage.googleapis.com/v1beta/models?key=gemini-key", "Gemini model list URL should target models endpoint");

    HttpResponse geminiResponse;
    geminiResponse.httpStatus = 200;
    geminiResponse.body = R"({"models":[{"name":"models/gemini-1.5-flash-001","baseModelId":"gemini-1.5-flash","version":"001","displayName":"Gemini 1.5 Flash","description":"Fast model","inputTokenLimit":1048576,"outputTokenLimit":8192,"supportedGenerationMethods":["generateContent","embedContent"],"thinking":true}],"nextPageToken":"next-page"})";
    auto geminiModels = gemini.ParseListModelsResponse(geminiResponse);
    Expect(geminiModels.ok, "Gemini model list response should parse");
    Expect(geminiModels.value.models.size() == 1, "Gemini model list should parse one model");
    Expect(geminiModels.value.models[0].id == "models/gemini-1.5-flash-001", "Gemini model resource name should parse");
    Expect(geminiModels.value.models[0].baseModelId == "gemini-1.5-flash", "Gemini base model id should parse");
    Expect(geminiModels.value.models[0].contextWindowTokens == 1048576, "Gemini input token limit should parse");
    Expect(geminiModels.value.models[0].outputTokenLimit == 8192, "Gemini output token limit should parse");
    Expect(geminiModels.value.models[0].supportedMethods.size() == 2, "Gemini supported methods should parse");
    Expect(geminiModels.value.nextPageToken == "next-page", "Gemini next page token should parse");

    auto fakeHttp = std::make_shared<FakeHttpClient>(openaiResponse);
    AIClient client(std::make_shared<OpenAICompatibleProvider>(openaiConfig), fakeHttp);
    auto listed = client.ListModels();
    Expect(listed.ok, "AIClient should list models through provider and HTTP client");
    Expect(fakeHttp->lastRequest.method == "GET", "AIClient model listing should execute GET request");
    Expect(listed.value.models.size() == 1, "AIClient model listing should parse provider response");
}

void TestConfigLoaderAndSecretRedaction() {
    std::vector<std::pair<std::string, std::string>> env = {
        {"AI_OPENAI_API_KEY", "secret-openai"},
        {"AI_OPENAI_BASE_URL", "https://unit.openai/v1"},
        {"AI_OPENAI_MODEL", "unit-model"},
        {"AI_OPENAI_TIMEOUT_MS", "1234"},
        {"AI_OPENAI_RETRIES", "4"},
        {"AI_OPENAI_ENABLED", "true"},
        {"AI_OPENAI_HEADER_X_TRACE", "trace-id"}
    };

    auto loaded = AIConfigLoader::LoadProviderFromPairs("openai", env);
    Expect(loaded.ok, "Config loader should load provider from env-like pairs");
    Expect(loaded.value.apiKey == "secret-openai", "Config loader should read API key");
    Expect(loaded.value.baseUrl == "https://unit.openai/v1", "Config loader should read base URL");
    Expect(loaded.value.defaultModel == "unit-model", "Config loader should read default model");
    Expect(loaded.value.timeoutMs == 1234, "Config loader should read timeout");
    Expect(loaded.value.retry.maxRetries == 4, "Config loader should read retry count");
    Expect(loaded.value.enabled, "Config loader should read enabled flag");
    Expect(loaded.value.customHeaders.at("X-Trace") == "trace-id", "Config loader should read custom header");
    Expect(loaded.value.RedactedSummary().find("secret-openai") == std::string::npos, "Redacted summary must not include API key");
}

void TestRetryPolicy() {
    AIRetryPolicy retry;
    retry.maxRetries = 3;
    retry.initialDelayMs = 100;
    retry.maxDelayMs = 1000;
    retry.backoffMultiplier = 3.0;

    Expect(retry.ShouldRetryHttpStatus(429), "Retry policy should retry rate limits");
    Expect(retry.ShouldRetryHttpStatus(503), "Retry policy should retry 5xx failures");
    Expect(!retry.ShouldRetryHttpStatus(401), "Retry policy should not retry auth failures");
    Expect(retry.DelayForAttemptMs(0) == 100, "Retry delay attempt 0 should use initial delay");
    Expect(retry.DelayForAttemptMs(1) == 300, "Retry delay attempt 1 should apply multiplier");
    Expect(retry.DelayForAttemptMs(5) == 1000, "Retry delay should cap at max delay");
}

} // namespace

int main() {
    TestProviderCatalogRegistersRequiredNames();
    TestOpenAICompatibleChatRequestAndResponse();
    TestAnthropicChatRequestAndResponse();
    TestGeminiChatRequestAndResponse();
    TestProviderModelListing();
    TestConfigLoaderAndSecretRedaction();
    TestRetryPolicy();

    if (gFailures != 0) {
        std::cerr << gFailures << " test failure(s)\n";
        return 1;
    }

    std::cout << "AI unit tests passed\n";
    return 0;
}
