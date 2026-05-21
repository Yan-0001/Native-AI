# Native AI

Native AI is a portable C++ AI provider repository for Android NDK and other
native C++ projects. It carries its own repository metadata, CI workflow,
docs, examples, tests, and CMake target.

The public API lives in the neutral `native_ai` namespace and does not depend on
any game, application, or repository-specific code.

## Repository Status

- Public repository: `https://github.com/Yan-0001/Native-AI`
- Default branch: `master`
- Primary library target: `native_ai`
- CMake alias/export target: `NativeAI::native_ai`
- Local verification: `./scripts/run-tests.sh`

When this repository is embedded as a submodule, make changes and commits here
first, push `master`, then update the host repository gitlink.

## Layout

```text
Native-AI/
  core/           Provider interfaces, request/response models, errors, retry policy
  providers/      Provider adapters and the default provider catalog
  http/           HTTP abstraction plus a libcurl implementation
  routing/        Provider selection and fallback routing
  tools/          Tool/function calling definitions and executor
  embeddings/     Embedding request and response aliases
  reranking/      Rerank request and response aliases
  multimodal/     Image, audio, video, STT, and TTS request models
  retrieval/      Search/retrieval request models
  config/         Environment-style configuration loader
  diagnostics/    Logger and metrics primitives
  examples/       Copyable usage examples
  tests/          Host-side unit tests for adapters and config parsing
```

## Clone

```sh
git clone https://github.com/Yan-0001/Native-AI.git
cd Native-AI
```

## Provider Model

The core module exposes one `AIProvider` interface for chat, streaming parsing,
model listing, and embeddings. Providers that expose OpenAI-compatible APIs use
`OpenAICompatibleProvider`; Anthropic Messages and Gemini GenerateContent have
dedicated adapters because their request and streaming formats differ.

`AIProviderCatalog::RegisterDefaults()` registers the provider names requested
by the module requirements, including frontier labs, routers, cloud gateways,
Asian providers, local servers, and capability-specific providers. Providers
with OpenAI-compatible or compatible gateway surfaces can be used immediately by
setting a base URL, API key, and model. Providers with cloud-specific auth
schemes should be configured through a gateway or extended with a small adapter
that implements `AIProvider`.

## Configuration

The loader reads neutral environment-style names:

```text
AI_OPENAI_API_KEY
AI_OPENAI_BASE_URL
AI_OPENAI_MODEL
AI_OPENAI_TIMEOUT_MS
AI_OPENAI_RETRIES
AI_OPENAI_ENABLED
AI_OPENAI_HEADER_X_TRACE
```

Provider names are uppercased and hyphens become underscores. For example,
`azure-openai` uses `AI_AZURE_OPENAI_*`. Never log `apiKey`; use
`AIProviderConfig::RedactedSummary()` for diagnostics.

## Basic Use

```cpp
#include "Native-AI/core/AI.hpp"

using namespace native_ai;

AIProviderRegistry registry;
AIProviderCatalog::RegisterDefaults(registry);

AIProviderConfig config;
config.providerName = "openai";
config.apiKey = "...";
config.baseUrl = "https://api.openai.com/v1";
config.defaultModel = "example-chat-model";

auto provider = registry.CreateProvider(config);
auto http = std::make_shared<AICurlHttpClient>();
AIClient client(provider.value, http);

AIChatRequest request;
request.messages.push_back(AIMessage::Text(AIRole::User, "Reply with one sentence."));

auto response = client.Chat(request);
```

## Host-Provided Dependencies

Native-AI does not vendor third-party dependency source or declare nested
submodules. The host build must provide external dependencies:

- nlohmann/json headers for serializers and parsers.
- libcurl only when building `AICurlHttpClient`.
- libcurl's own TLS, DNS, compression, OpenSSL, libpsl, and platform
  dependencies as selected by the host's libcurl build.

Projects that already have a platform HTTP layer can skip curl entirely by
implementing `IAIHttpClient` or configuring CMake with
`-DNATIVE_AI_ENABLE_CURL_CLIENT=OFF`.

## CMake

```cmake
set(NATIVE_AI_JSON_INCLUDE_DIR /path/to/nlohmann-json/single_include)
add_subdirectory(Native-AI)
target_link_libraries(your_target PRIVATE NativeAI::native_ai)
```

If `nlohmann_json::nlohmann_json` is available through `find_package`, the
explicit include variable is not needed. `AICurlHttpClient` uses CMake's
external `CURL::libcurl` target.

The install/export metadata emits `NativeAIConfig.cmake` and
`NativeAITargets.cmake` for package-style consumers.

## Portability Notes

- The module requires C++17 or newer and is tested with C++26.
- No secrets, model IDs, or project paths are hardcoded into core logic.
- `AICurlHttpClient` is optional. Other projects can implement `IAIHttpClient`
  for platform networking, tests, or custom TLS/auth behavior.
- The core request/response models include chat, streaming, tools, JSON
  structured output, model listings, embeddings, reranking, multimodal media,
  speech, and retrieval types.
- Fallback routing is handled by `AIRouter` and `AIFallbackStrategy`.

## Verification

Run the host unit tests:

```sh
./scripts/run-tests.sh
```

`run-tests.sh` configures and builds the CMake test target, runs CTest, then
compiles the same unit suite with C++26, exceptions disabled, and RTTI disabled.
Review diffs for host-specific names, secrets, deployment identifiers, and
private endpoints before publishing reusable module changes.

For Android builds, add the same provider/config `.cpp` files plus
`Native-AI/http/AICurlHttpClient.cpp` when linking with a host-provided libcurl.
