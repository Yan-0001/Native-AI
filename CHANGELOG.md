# Changelog

## Unreleased

- Added unified model-listing request/response models, `AIClient::ListModels`,
  and OpenAI-compatible, Anthropic, and Gemini list-model implementations.
- Removed nested third-party dependency submodules; hosts now provide
  nlohmann/json and optional libcurl plus its OpenSSL/libpsl dependency chain.
- Documented the published repository, default branch, submodule workflow,
  CMake export target, and verification expectations.
- Clarified the security boundary between reusable provider code and host
  application deployment configuration.

## 0.1.0

- Added portable provider core, normalized request/response models, retry
  policy, provider registry, and routing.
- Added OpenAI-compatible, Anthropic Messages, and Gemini GenerateContent
  adapters.
- Added catalog aliases for frontier, router, cloud, Asian, local, and
  capability-specific providers.
- Added tool calling, structured output, streaming event parsing, embeddings,
  reranking, multimodal, retrieval, diagnostics, examples, tests, and CI.
