# Integration Guide

## As A Git Submodule

From a host project:

```sh
git submodule add https://github.com/Yan-0001/Native-AI.git path/to/Native-AI
git submodule update --init --recursive
```

Pin the host repository to a reviewed Native-AI commit. When changing the
module, commit and push inside `path/to/Native-AI` first, then update the host
gitlink.

Then add the module sources to the host build:

```text
Native-AI/http/AICurlHttpClient.cpp
Native-AI/providers/openai_compatible/OpenAICompatibleProvider.cpp
Native-AI/providers/anthropic/AnthropicProvider.cpp
Native-AI/providers/gemini/GeminiProvider.cpp
Native-AI/providers/catalog/AIProviderCatalog.cpp
Native-AI/config/AIConfigLoader.cpp
```

Include paths:

```text
Native-AI/
Native-AI/third_party/json/single_include/
```

Link libcurl only if using `AICurlHttpClient`. Hosts can avoid libcurl by
implementing `IAIHttpClient`.

## As A CMake Dependency

```cmake
add_subdirectory(path/to/Native-AI)
target_link_libraries(your_target PRIVATE NativeAI::native_ai)
```

The underlying target name is also `native_ai` for hosts that prefer direct
target links.

## Minimal Host Code

```cpp
#include "Native-AI/core/AI.hpp"

using namespace native_ai;

AIProviderRegistry registry;
AIProviderCatalog::RegisterDefaults(registry);

AIProviderConfig config;
config.providerName = "openai";
config.apiKey = LoadSecret("AI_OPENAI_API_KEY");
config.baseUrl = "https://api.openai.com/v1";
config.defaultModel = LoadConfig("AI_OPENAI_MODEL");

auto provider = registry.CreateProvider(config);
AIClient client(provider.value, std::make_shared<AICurlHttpClient>());

auto models = client.ListModels();
```

## Embedding Application Responsibilities

- Provide secrets securely.
- Select provider and model names.
- Own TLS, proxy, and platform network policy if the default curl client is not
  appropriate.
- Decide what user data is sent to providers.
- Persist routing preferences outside this module.
- Apply provider allowlists, regional policy, retention rules, and audit
  logging before sending sensitive data.

Model listing uses the same configured provider credentials and retry policy as
chat and embeddings. Hosts should treat returned model IDs as account- and
region-specific runtime data, not as hardcoded defaults.

## Verification After Integration

Inside the Native-AI checkout, run:

```sh
./scripts/check-no-project-leaks.sh
./scripts/run-tests.sh
```

Then run the host project's normal build with the selected provider/config
sources and either `AICurlHttpClient` plus libcurl or a custom `IAIHttpClient`.
