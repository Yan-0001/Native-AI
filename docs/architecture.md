# Architecture

Native AI is split around stable public contracts and provider-specific
adapters.

## Core

`core/` owns:

- `AIProvider`: provider interface for chat, stream parsing, and embeddings.
- `AIClient`: single-provider request lifecycle with retry support.
- `AIProviderRegistry`: dynamic provider registration and factory creation.
- `AIModels`: normalized chat, stream, tool, embedding, rerank, media, speech,
  and retrieval models.
- `AIError`: normalized errors and `AIResult<T>`.
- `AIConfig`: provider credentials and runtime settings.

The core does not know about any embedding application and does not own network
transport. HTTP is abstracted through `IAIHttpClient`.

## Providers

Providers convert normalized requests into documented HTTP request bodies and
convert provider responses back into normalized models.

Implemented adapters:

- `OpenAICompatibleProvider`: chat completions, SSE chunks, embeddings, tool
  calls, and structured output for OpenAI-compatible endpoints.
- `AnthropicProvider`: Messages API request/response format, tool use, SSE
  deltas, and structured-output fallback instruction.
- `GeminiProvider`: GenerateContent request/response format, function
  declarations, JSON mode, streaming chunks, and embeddings.

The catalog registers aliases and default base URLs without hardcoding models
or credentials.

## Routing

`AIRouter` accepts an `AIFallbackStrategy`, selects matching providers, creates
clients from registered configs, and tries each target until one succeeds or all
targets fail.

Routing modes are metadata-driven. Cost, latency, and quality rankings are not
hardcoded because those values are account, region, and date dependent.

## Dependencies

The repository links third-party code as submodules:

- `third_party/json`: nlohmann/json for JSON serialization.
- `third_party/curl`: curl source for projects that vendor libcurl.

Applications may instead provide system packages or their own HTTP client.
