# Repository Guidelines

## Scope

This repository is a standalone native C++ AI provider module. Keep the public
API neutral, portable, and independent from any embedding application.

## Structure

- `core/`: public interfaces, request and response models, errors, retry policy,
  provider registry, and aggregate include.
- `providers/`: provider adapters and the default provider catalog.
- `http/`: HTTP abstraction and libcurl client.
- `routing/`: provider selection and fallback routing.
- `tools/`: tool/function calling executor helpers.
- `embeddings/`, `reranking/`, `multimodal/`, `retrieval/`: capability models.
- `config/`: environment-style config loader.
- `diagnostics/`: logger and metrics primitives.
- `examples/`: small copyable usage samples.
- `tests/`: host-side unit tests.
- `third_party/`: Git submodules only.

## Development

Use C++17-compatible public APIs unless a higher standard is explicitly
required. The module is tested with C++26 and with exceptions and RTTI disabled
to match constrained native builds.

Run:

```sh
git submodule update --init --recursive
./scripts/run-tests.sh
```

Do not commit real API keys, tokens, account IDs, model deployment names, or
private endpoints. Keep examples on dummy values.

## Provider Rules

Provider adapters must implement documented HTTP wire formats. If a provider is
registered through the OpenAI-compatible adapter, document whether the provider
officially exposes an OpenAI-compatible endpoint, is expected to be used through
a compatible gateway, or needs a future custom adapter for full feature parity.

Do not hardcode model names, API keys, or customer-specific base URLs into core
logic. Use `AIProviderConfig` and environment-style config.

## Verification

Before claiming work is complete:

```sh
./scripts/check-no-project-leaks.sh
./scripts/run-tests.sh
```

For changes that touch `AICurlHttpClient.cpp`, also verify a build that links
against libcurl on the target platform.
