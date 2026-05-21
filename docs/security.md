# Security Notes

## Secret Handling

The module never needs secrets at compile time. API keys, organization IDs,
project IDs, cloud profiles, and custom headers are runtime configuration.

Use:

- `AIProviderConfig` for in-process configuration.
- `AIConfigLoader` for environment-style loading.
- `AIProviderConfig::RedactedSummary()` for logs.

Do not print raw provider configs.

## Data Boundary

Request models are explicit. The module does not inspect host process memory,
files, environment variables beyond requested provider config names, or device
identifiers.

Host applications decide which prompts, files, embeddings, audio, images,
tool-call arguments, and retrieval content are allowed to leave the device or
process. Native AI should not add ambient data collection to make provider
requests more convenient.

## Transport Boundary

`AICurlHttpClient` is a convenience implementation. Security-sensitive hosts
should inject an `IAIHttpClient` implementation that enforces their TLS,
certificate pinning, proxy, timeout, retry, and audit requirements.

`AICurlHttpClient` should rely on libcurl TLS verification defaults unless a
host deliberately provides a different network policy outside this module.

## Provider Risk

Provider capabilities change over time. Treat catalog capability metadata as a
routing hint, not a legal, privacy, or compliance guarantee. Applications should
apply their own provider allowlist before sending sensitive data.

When cloud providers require OAuth, request signing, or regional deployment
paths, keep those credentials and account selectors in host configuration or a
provider-specific adapter. Do not hardcode them in the shared catalog.
