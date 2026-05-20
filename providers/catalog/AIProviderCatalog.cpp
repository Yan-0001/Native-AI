#include "AIProviderCatalog.hpp"

#include "../anthropic/AnthropicProvider.hpp"
#include "../gemini/GeminiProvider.hpp"
#include "../openai_compatible/OpenAICompatibleProvider.hpp"

namespace native_ai {
namespace {

enum class AdapterKind {
    OpenAICompatible,
    Anthropic,
    Gemini
};

struct ProviderSeed {
    const char* name;
    const char* displayName;
    const char* category;
    const char* baseUrl;
    int tier;
    AdapterKind adapter;
    bool local = false;
};

AIProviderPtr MakeProvider(AdapterKind adapter, AIProviderConfig config) {
    switch (adapter) {
        case AdapterKind::Anthropic:
            if (config.baseUrl.empty()) {
                config.baseUrl = "https://api.anthropic.com";
            }
            return std::make_shared<AnthropicProvider>(std::move(config));
        case AdapterKind::Gemini:
            if (config.baseUrl.empty()) {
                config.baseUrl = "https://generativelanguage.googleapis.com/v1beta";
            }
            return std::make_shared<GeminiProvider>(std::move(config));
        case AdapterKind::OpenAICompatible:
            return std::make_shared<OpenAICompatibleProvider>(std::move(config));
    }
    return std::make_shared<OpenAICompatibleProvider>(std::move(config));
}

AIProviderDescriptor DescriptorFromSeed(const ProviderSeed& seed) {
    AIProviderDescriptor descriptor;
    descriptor.name = AIProviderRegistry::NormalizeName(seed.name);
    descriptor.displayName = seed.displayName;
    descriptor.category = seed.category;
    descriptor.tier = seed.tier;
    descriptor.envPrefix = "AI_" + descriptor.name;
    switch (seed.adapter) {
        case AdapterKind::Anthropic:
            descriptor.adapterKind = "anthropic-messages";
            descriptor.capabilities = AnthropicCapabilities();
            break;
        case AdapterKind::Gemini:
            descriptor.adapterKind = "gemini-generate-content";
            descriptor.capabilities = GeminiCapabilities();
            break;
        case AdapterKind::OpenAICompatible:
            descriptor.adapterKind = "openai-compatible";
            descriptor.capabilities = OpenAICompatibleCapabilities();
            break;
    }
    descriptor.capabilities.localOffline = seed.local;
    return descriptor;
}

AIProviderRegistry::Factory FactoryFromSeed(const ProviderSeed& seed) {
    return [seed](AIProviderConfig config) -> AIProviderPtr {
        config.providerName = AIProviderRegistry::NormalizeName(seed.name);
        if (config.baseUrl.empty() && seed.baseUrl && seed.baseUrl[0] != '\0') {
            config.baseUrl = seed.baseUrl;
        }
        return MakeProvider(seed.adapter, std::move(config));
    };
}

} // namespace

void AIProviderCatalog::RegisterDefaults(AIProviderRegistry& registry) {
    const ProviderSeed providers[] = {
        {"openai", "OpenAI", "frontier", "https://api.openai.com/v1", 1, AdapterKind::OpenAICompatible},
        {"anthropic", "Anthropic Claude", "frontier", "https://api.anthropic.com", 1, AdapterKind::Anthropic},
        {"google", "Google Gemini", "frontier", "https://generativelanguage.googleapis.com/v1beta", 1, AdapterKind::Gemini},
        {"gemini", "Google Gemini", "frontier", "https://generativelanguage.googleapis.com/v1beta", 1, AdapterKind::Gemini},
        {"vertexai", "Google Vertex AI", "cloud", "", 1, AdapterKind::Gemini},
        {"google-vertex-ai", "Google Vertex AI", "cloud", "", 1, AdapterKind::Gemini},
        {"openrouter", "OpenRouter", "router", "https://openrouter.ai/api/v1", 1, AdapterKind::OpenAICompatible},
        {"xai", "xAI Grok", "frontier", "https://api.x.ai/v1", 1, AdapterKind::OpenAICompatible},
        {"grok", "xAI Grok", "frontier", "https://api.x.ai/v1", 1, AdapterKind::OpenAICompatible},
        {"deepseek", "DeepSeek", "asian", "https://api.deepseek.com/v1", 1, AdapterKind::OpenAICompatible},
        {"moonshot", "MoonshotAI Kimi", "asian", "https://api.moonshot.ai/v1", 1, AdapterKind::OpenAICompatible},
        {"kimi", "MoonshotAI Kimi", "asian", "https://api.moonshot.ai/v1", 1, AdapterKind::OpenAICompatible},
        {"qwen", "Alibaba Cloud Model Studio Qwen", "asian", "https://dashscope.aliyuncs.com/compatible-mode/v1", 1, AdapterKind::OpenAICompatible},
        {"alibaba-cloud", "Alibaba Cloud Model Studio", "asian", "https://dashscope.aliyuncs.com/compatible-mode/v1", 1, AdapterKind::OpenAICompatible},
        {"minimax", "MiniMax", "asian", "https://api.minimax.chat/v1", 1, AdapterKind::OpenAICompatible},
        {"mistral", "Mistral AI", "frontier", "https://api.mistral.ai/v1", 1, AdapterKind::OpenAICompatible},
        {"cohere", "Cohere", "frontier", "https://api.cohere.com/compatibility/v1", 1, AdapterKind::OpenAICompatible},
        {"meta", "Meta Llama", "open-weight", "", 1, AdapterKind::OpenAICompatible},
        {"llama", "Meta Llama", "open-weight", "", 1, AdapterKind::OpenAICompatible},
        {"azure-openai", "Azure OpenAI", "cloud", "", 1, AdapterKind::OpenAICompatible},
        {"azure-ai-foundry", "Azure AI Foundry", "cloud", "", 2, AdapterKind::OpenAICompatible},
        {"bedrock", "Amazon Bedrock", "cloud", "", 1, AdapterKind::OpenAICompatible},
        {"aws-bedrock", "Amazon Bedrock", "cloud", "", 1, AdapterKind::OpenAICompatible},
        {"huggingface", "Hugging Face Inference Providers", "router", "https://router.huggingface.co/v1", 1, AdapterKind::OpenAICompatible},
        {"together", "Together AI", "router", "https://api.together.xyz/v1", 1, AdapterKind::OpenAICompatible},
        {"fireworks", "Fireworks AI", "router", "https://api.fireworks.ai/inference/v1", 1, AdapterKind::OpenAICompatible},
        {"groq", "Groq", "router", "https://api.groq.com/openai/v1", 1, AdapterKind::OpenAICompatible},
        {"perplexity", "Perplexity AI", "specialized", "https://api.perplexity.ai", 1, AdapterKind::OpenAICompatible},
        {"ollama", "Ollama", "local", "http://127.0.0.1:11434/v1", 1, AdapterKind::OpenAICompatible, true},
        {"baidu", "Baidu ERNIE Qianfan", "asian", "", 2, AdapterKind::OpenAICompatible},
        {"qianfan", "Baidu ERNIE Qianfan", "asian", "", 2, AdapterKind::OpenAICompatible},
        {"tencent", "Tencent Hunyuan", "asian", "", 2, AdapterKind::OpenAICompatible},
        {"hunyuan", "Tencent Hunyuan", "asian", "", 2, AdapterKind::OpenAICompatible},
        {"zhipu", "Zhipu AI GLM", "asian", "https://open.bigmodel.cn/api/paas/v4", 2, AdapterKind::OpenAICompatible},
        {"glm", "Zhipu AI GLM", "asian", "https://open.bigmodel.cn/api/paas/v4", 2, AdapterKind::OpenAICompatible},
        {"oneai", "01.AI Yi", "asian", "https://api.lingyiwanwu.com/v1", 2, AdapterKind::OpenAICompatible},
        {"yi", "01.AI Yi", "asian", "https://api.lingyiwanwu.com/v1", 2, AdapterKind::OpenAICompatible},
        {"doubao", "ByteDance Doubao", "asian", "https://ark.cn-beijing.volces.com/api/v3", 2, AdapterKind::OpenAICompatible},
        {"volcano", "Volcano Engine", "asian", "https://ark.cn-beijing.volces.com/api/v3", 2, AdapterKind::OpenAICompatible},
        {"sensenova", "SenseNova", "asian", "", 3, AdapterKind::OpenAICompatible},
        {"baichuan", "Baichuan AI", "asian", "https://api.baichuan-ai.com/v1", 3, AdapterKind::OpenAICompatible},
        {"stepfun", "StepFun", "asian", "https://api.stepfun.com/v1", 3, AdapterKind::OpenAICompatible},
        {"iflytek", "iFlytek Spark", "asian", "", 3, AdapterKind::OpenAICompatible},
        {"pangu", "Huawei Cloud Pangu", "asian", "", 3, AdapterKind::OpenAICompatible},
        {"huawei-pangu", "Huawei Cloud Pangu", "asian", "", 3, AdapterKind::OpenAICompatible},
        {"ant-bailing", "Ant Group BaiLing", "asian", "", 3, AdapterKind::OpenAICompatible},
        {"longcat", "Meituan LongCat", "asian", "", 3, AdapterKind::OpenAICompatible},
        {"hyperclova", "Naver HyperCLOVA X", "asian", "", 3, AdapterKind::OpenAICompatible},
        {"naver", "Naver HyperCLOVA X", "asian", "", 3, AdapterKind::OpenAICompatible},
        {"upstage", "Upstage", "asian", "https://api.upstage.ai/v1", 3, AdapterKind::OpenAICompatible},
        {"sakana", "Sakana AI", "asian", "", 3, AdapterKind::OpenAICompatible},
        {"preferred-networks", "Preferred Networks", "asian", "", 3, AdapterKind::OpenAICompatible},
        {"ai21", "AI21 Labs", "frontier", "", 2, AdapterKind::OpenAICompatible},
        {"aleph-alpha", "Aleph Alpha", "frontier", "", 3, AdapterKind::OpenAICompatible},
        {"inflection", "Inflection AI", "frontier", "", 3, AdapterKind::OpenAICompatible},
        {"adept", "Adept AI", "frontier", "", 3, AdapterKind::OpenAICompatible},
        {"watsonx", "IBM watsonx.ai", "cloud", "", 2, AdapterKind::OpenAICompatible},
        {"ibm-watsonx", "IBM watsonx.ai", "cloud", "", 2, AdapterKind::OpenAICompatible},
        {"cloudflare", "Cloudflare Workers AI", "cloud", "", 2, AdapterKind::OpenAICompatible},
        {"replicate", "Replicate", "router", "", 2, AdapterKind::OpenAICompatible},
        {"deepinfra", "DeepInfra", "router", "https://api.deepinfra.com/v1/openai", 2, AdapterKind::OpenAICompatible},
        {"siliconflow", "SiliconFlow", "router", "https://api.siliconflow.cn/v1", 2, AdapterKind::OpenAICompatible},
        {"nvidia", "NVIDIA NIM", "router", "https://integrate.api.nvidia.com/v1", 2, AdapterKind::OpenAICompatible},
        {"nvidia-nim", "NVIDIA NIM", "router", "https://integrate.api.nvidia.com/v1", 2, AdapterKind::OpenAICompatible},
        {"cerebras", "Cerebras Inference", "router", "https://api.cerebras.ai/v1", 2, AdapterKind::OpenAICompatible},
        {"sambanova", "SambaNova Cloud", "router", "https://api.sambanova.ai/v1", 2, AdapterKind::OpenAICompatible},
        {"databricks", "Databricks Mosaic AI", "cloud", "", 2, AdapterKind::OpenAICompatible},
        {"mosaic-ai", "Databricks Mosaic AI", "cloud", "", 2, AdapterKind::OpenAICompatible},
        {"snowflake", "Snowflake Cortex AI", "cloud", "", 2, AdapterKind::OpenAICompatible},
        {"oracle", "Oracle OCI Generative AI", "cloud", "", 2, AdapterKind::OpenAICompatible},
        {"oci", "Oracle OCI Generative AI", "cloud", "", 2, AdapterKind::OpenAICompatible},
        {"salesforce", "Salesforce Einstein", "cloud", "", 3, AdapterKind::OpenAICompatible},
        {"sap-ai-core", "SAP AI Core", "cloud", "", 3, AdapterKind::OpenAICompatible},
        {"litellm", "LiteLLM Gateway", "router", "", 2, AdapterKind::OpenAICompatible},
        {"portkey", "Portkey", "router", "https://api.portkey.ai/v1", 2, AdapterKind::OpenAICompatible},
        {"vercel-ai-gateway", "Vercel AI Gateway", "router", "", 2, AdapterKind::OpenAICompatible},
        {"baseten", "Baseten", "router", "", 3, AdapterKind::OpenAICompatible},
        {"modal", "Modal", "router", "", 3, AdapterKind::OpenAICompatible},
        {"anyscale", "Anyscale Endpoints", "router", "https://api.endpoints.anyscale.com/v1", 3, AdapterKind::OpenAICompatible},
        {"lepton", "Lepton AI", "router", "", 3, AdapterKind::OpenAICompatible},
        {"novita", "Novita AI", "router", "https://api.novita.ai/v3/openai", 3, AdapterKind::OpenAICompatible},
        {"hyperbolic", "Hyperbolic", "router", "https://api.hyperbolic.xyz/v1", 3, AdapterKind::OpenAICompatible},
        {"nebius", "Nebius AI Studio", "router", "https://api.studio.nebius.com/v1", 3, AdapterKind::OpenAICompatible},
        {"lmstudio", "LM Studio", "local", "http://127.0.0.1:1234/v1", 3, AdapterKind::OpenAICompatible, true},
        {"llamacpp", "llama.cpp server", "local", "http://127.0.0.1:8080/v1", 3, AdapterKind::OpenAICompatible, true},
        {"vllm", "vLLM OpenAI-compatible server", "local", "http://127.0.0.1:8000/v1", 3, AdapterKind::OpenAICompatible, true},
        {"tgi", "Text Generation Inference", "local", "", 3, AdapterKind::OpenAICompatible, true},
        {"localai", "LocalAI", "local", "http://127.0.0.1:8080/v1", 3, AdapterKind::OpenAICompatible, true},
        {"jan", "Jan", "local", "http://127.0.0.1:1337/v1", 3, AdapterKind::OpenAICompatible, true},
        {"msty", "Msty", "local", "", 3, AdapterKind::OpenAICompatible, true},
        {"openvino-genai", "OpenVINO GenAI", "local", "", 3, AdapterKind::OpenAICompatible, true},
        {"onnxruntime-genai", "ONNX Runtime GenAI", "local", "", 3, AdapterKind::OpenAICompatible, true},
        {"voyage", "Voyage AI", "specialized", "https://api.voyageai.com/v1", 3, AdapterKind::OpenAICompatible},
        {"jina", "Jina AI", "specialized", "https://api.jina.ai/v1", 3, AdapterKind::OpenAICompatible},
        {"nomic", "Nomic AI", "specialized", "https://api-atlas.nomic.ai/v1", 3, AdapterKind::OpenAICompatible},
        {"tavily", "Tavily AI", "specialized", "https://api.tavily.com", 3, AdapterKind::OpenAICompatible},
        {"exa", "Exa AI", "specialized", "https://api.exa.ai", 3, AdapterKind::OpenAICompatible},
        {"you", "You.com API", "specialized", "https://chat-api.you.com", 3, AdapterKind::OpenAICompatible},
        {"brave-search", "Brave Search AI", "specialized", "https://api.search.brave.com", 3, AdapterKind::OpenAICompatible},
        {"pinecone", "Pinecone Assistant", "specialized", "", 3, AdapterKind::OpenAICompatible},
        {"weaviate", "Weaviate Generative Modules", "specialized", "", 3, AdapterKind::OpenAICompatible},
        {"assemblyai", "AssemblyAI", "specialized", "https://api.assemblyai.com", 3, AdapterKind::OpenAICompatible},
        {"deepgram", "Deepgram", "specialized", "https://api.deepgram.com/v1", 3, AdapterKind::OpenAICompatible},
        {"elevenlabs", "ElevenLabs", "specialized", "https://api.elevenlabs.io/v1", 3, AdapterKind::OpenAICompatible},
        {"cartesia", "Cartesia", "specialized", "https://api.cartesia.ai", 3, AdapterKind::OpenAICompatible},
        {"playht", "PlayHT", "specialized", "https://api.play.ht/api/v2", 3, AdapterKind::OpenAICompatible},
        {"resemble", "Resemble AI", "specialized", "https://app.resemble.ai/api/v2", 3, AdapterKind::OpenAICompatible},
        {"stability", "Stability AI", "specialized", "https://api.stability.ai", 3, AdapterKind::OpenAICompatible},
        {"blackforest", "Black Forest Labs", "specialized", "https://api.bfl.ai/v1", 3, AdapterKind::OpenAICompatible},
        {"runway", "Runway", "specialized", "https://api.dev.runwayml.com/v1", 3, AdapterKind::OpenAICompatible},
        {"luma", "Luma AI", "specialized", "https://api.lumalabs.ai", 3, AdapterKind::OpenAICompatible},
        {"pika", "Pika", "specialized", "https://api.pika.art", 3, AdapterKind::OpenAICompatible},
        {"ideogram", "Ideogram", "specialized", "https://api.ideogram.ai", 3, AdapterKind::OpenAICompatible},
        {"leonardo", "Leonardo AI", "specialized", "https://cloud.leonardo.ai/api/rest/v1", 3, AdapterKind::OpenAICompatible},
        {"recraft", "Recraft", "specialized", "https://external.api.recraft.ai/v1", 3, AdapterKind::OpenAICompatible},
        {"suno", "Suno", "specialized", "", 3, AdapterKind::OpenAICompatible},
        {"udio", "Udio", "specialized", "", 3, AdapterKind::OpenAICompatible}
    };

    for (const ProviderSeed& seed : providers) {
        registry.RegisterDescriptor(DescriptorFromSeed(seed), FactoryFromSeed(seed));
    }
}

} // namespace native_ai
