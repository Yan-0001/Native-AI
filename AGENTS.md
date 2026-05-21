# Repository Guidelines

## Scope

This repository is a standalone native C++ AI provider module. Keep the public
API neutral, portable, and independent from any embedding application.

The canonical remote is `https://github.com/Yan-0001/Native-AI.git`, with
`master` as the default branch. When this repository is used as a Git submodule,
commit and push changes here first, then update the host gitlink.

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

## Development

Use C++17-compatible public APIs unless a higher standard is explicitly
required. The module is tested with C++26 and with exceptions and RTTI disabled
to match constrained native builds.

Native-AI must not vendor third-party dependency source or declare nested
submodules. Hosts provide nlohmann/json, and hosts provide libcurl plus its
OpenSSL/libpsl/platform dependency chain when using `AICurlHttpClient`.

Run:

```sh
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

Cloud providers that need request signing, OAuth exchange, regional deployment
paths, or provider-native non-chat APIs should gain focused adapters or helper
modules instead of leaking those details into the core request models.

## Verification

Before claiming work is complete:

```sh
./scripts/run-tests.sh
```

For changes that touch `AICurlHttpClient.cpp`, also verify a build that links
against libcurl on the target platform.
Review diffs for host-specific names, secrets, deployment identifiers, and
private endpoints before publishing.
