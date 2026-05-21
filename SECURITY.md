# Security Policy

## Secrets

Do not commit API keys, OAuth tokens, service-account material, private base
URLs, deployment names, or customer data. Use environment variables or a host
application secret store, then pass values through `AIProviderConfig`.

`AIProviderConfig::RedactedSummary()` is the approved diagnostic surface for
configuration logs. It intentionally hides secrets and sensitive identifiers.

Examples, tests, docs, and CI configuration must use dummy values only. Do not
commit provider-specific deployment names if they identify a private account or
tenant.

## Network Behavior

The module sends only request data explicitly provided through public request
models. It does not collect device identifiers, host application state, or
ambient process data.

`AICurlHttpClient` uses libcurl defaults for TLS verification. Applications that
need custom certificate stores, proxy policy, mTLS, or platform-specific network
controls should implement `IAIHttpClient` and inject that client into
`AIClient` or `AIRouter`.

Provider catalog metadata is a routing hint. Hosts remain responsible for
provider allowlists, data classification, retention policy, regional controls,
and audit logging before sending sensitive content to any remote service.

## Submodule Boundary

When Native AI is embedded in another repository, keep host secrets and runtime
state outside this submodule. Commit reusable adapters, models, and tests here;
keep deployment configuration in the embedding application.

## Reporting

Open a private security advisory in the hosting repository or contact the
maintainers through the repository's configured private channel.
