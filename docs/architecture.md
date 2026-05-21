# Architecture

Native AI is split around stable public contracts and provider-specific
adapters.

## Core

`core/` owns:

- `AIProvider`: provider interface for chat, stream parsing, and embeddings.
- `AIClient`: single-provider request lifecycle with retry support.
- `AIProviderRegistry`: dynamic provider registration and factory creation.
- `AIModels`: normalized chat, stream, tool, model-listing, embedding, rerank,
  media, speech, and retrieval models.
- `AIError`: normalized errors and `AIResult<T>`.
- `AIConfig`: provider credentials and runtime settings.

The core does not know about any embedding application and does not own network
transport. HTTP is abstracted through `IAIHttpClient`.

The published library target is `native_ai`; CMake consumers can link through
the `NativeAI::native_ai` alias or the exported package target after install.

## Providers

Providers convert normalized requests into documented HTTP request bodies and
convert provider responses back into normalized models.

Implemented adapters:

- `OpenAICompatibleProvider`: chat completions, SSE chunks, embeddings, tool
  calls, model listing, and structured output for OpenAI-compatible endpoints.
- `AnthropicProvider`: Messages API request/response format, tool use, SSE
  deltas, model listing, and structured-output fallback instruction.
- `GeminiProvider`: GenerateContent request/response format, function
  declarations, JSON mode, streaming chunks, model listing, and embeddings.

The catalog registers aliases and default base URLs without hardcoding models
or credentials.

Catalog descriptors intentionally avoid account-specific model names. Provider
availability, model routing, price, latency, and legal suitability remain host
application policy decisions.

## Routing

`AIRouter` accepts an `AIFallbackStrategy`, selects matching providers, creates
clients from registered configs, and tries each target until one succeeds or all
targets fail.

Routing modes are metadata-driven. Cost, latency, and quality rankings are not
hardcoded because those values are account, region, and date dependent.

## Dependencies

The repository does not vendor third-party dependency source and does not
declare nested submodules. Host builds provide:

- nlohmann/json for JSON serialization.
- libcurl only when building `AICurlHttpClient`.
- libcurl's OpenSSL, libpsl, resolver, compression, and platform dependencies
  according to the host's selected libcurl build.

Applications may provide system packages, parent-repository dependencies, or
their own HTTP client implementation.

## Repository Boundary

This repository is safe to embed as a Git submodule. Its public interfaces,
examples, tests, and docs must stay independent from any host repository. When
used as a submodule, push changes to this repository first and let the host
repository record only the desired commit through its gitlink.
