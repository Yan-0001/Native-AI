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

## Transport Boundary

`AICurlHttpClient` is a convenience implementation. Security-sensitive hosts
should inject an `IAIHttpClient` implementation that enforces their TLS,
certificate pinning, proxy, timeout, retry, and audit requirements.

## Provider Risk

Provider capabilities change over time. Treat catalog capability metadata as a
routing hint, not a legal, privacy, or compliance guarantee. Applications should
apply their own provider allowlist before sending sensitive data.
