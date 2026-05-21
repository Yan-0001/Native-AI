# Providers

The catalog registers the provider names from the module requirements so an
application can route by stable aliases. Capability metadata distinguishes
OpenAI-compatible, Anthropic Messages, Gemini GenerateContent, cloud, router,
specialized, and local/offline providers.

Descriptors include display name, category, adapter kind, environment prefix,
capability flags, and a tier hint. They do not include account-specific model
IDs, credentials, deployment names, pricing assumptions, or regional policy.

## Adapter Types

`openai-compatible` providers use:

```text
POST {baseUrl}/chat/completions
POST {baseUrl}/embeddings
GET  {baseUrl}/models
Authorization: Bearer {apiKey}
```

This adapter covers OpenAI, OpenRouter, xAI, DeepSeek, Qwen compatible mode,
Mistral, Groq, Together, Fireworks, Hugging Face router, Ollama, LM Studio,
vLLM, LocalAI, and similar gateways.

`anthropic-messages` providers use:

```text
POST {baseUrl}/v1/messages
GET  {baseUrl}/v1/models
x-api-key: {apiKey}
anthropic-version: {apiVersion}
```

`gemini-generate-content` providers use:

```text
POST {baseUrl}/models/{model}:generateContent?key={apiKey}
POST {baseUrl}/models/{model}:streamGenerateContent?alt=sse&key={apiKey}
POST {baseUrl}/models/{model}:embedContent?key={apiKey}
GET  {baseUrl}/models?key={apiKey}
```

Model listing normalizes provider response shapes into `AIModelListResponse`.
OpenAI-compatible responses map `id`, `owned_by`, and Unix `created` fields.
Anthropic responses map `id`, `display_name`, `created_at`, and pagination
fields. Gemini responses map resource `name`, `baseModelId`, token limits,
supported generation methods, and `nextPageToken`.

## Cloud Providers

Some cloud providers require request signing, regional deployment paths, or
OAuth token exchange. The catalog registers them so routing and config are
stable, but full production use should either:

- point `baseUrl` at an OpenAI-compatible gateway for that provider, or
- add a dedicated adapter that implements the provider's native auth and wire
  format.

Hosts should treat cloud and specialized provider entries as integration
anchors, not as a guarantee that the generic chat adapter covers every feature.

## Adding a Provider

1. Add a catalog descriptor.
2. Reuse an existing adapter when the provider documents compatible HTTP
   semantics.
3. Add a dedicated adapter for custom auth, streaming, or response shapes.
4. Add tests for request body, headers, response parsing, error mapping, and
   streaming chunks.
5. Document required config variables.

Keep provider docs dated by capability and adapter shape instead of current
model rankings. Model lineups, pricing, rate limits, and regional availability
change outside this repository.
