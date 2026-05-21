# Testing

Native AI has two primary test paths.

## Repository Test Script

```sh
./scripts/run-tests.sh
```

This runs:

- CMake configure/build.
- CTest for `native_ai_tests`.
- A direct C++26 build with `-fno-exceptions -fno-rtti`.

This path verifies the public headers, provider serializers/parsers, catalog
registration, config loader, and constrained native compiler flags without
making network calls.

## Portability Review

Before publishing submodule commits, review diffs for host-specific names,
secrets, deployment identifiers, and private endpoints so the repository remains
portable for unrelated host applications.

## Provider Adapter Coverage

`tests/AIUnitTests.cpp` verifies:

- catalog registration for required provider aliases,
- OpenAI-compatible chat/tool/structured-output request bodies,
- OpenAI-compatible response and stream parsing,
- Anthropic Messages request/response parsing,
- Gemini GenerateContent request/response parsing,
- model-listing request builders and response parsers for OpenAI-compatible,
  Anthropic, and Gemini adapters,
- environment-style config parsing and secret redaction,
- retry delay and status classification.

Network calls are intentionally excluded from unit tests. Integration tests
should inject test credentials and run against explicit provider allowlists.

## Host Integration Checks

After changing source lists, include paths, or `AICurlHttpClient`, run the host
project's native build that consumes this module. Hosts that inject their own
`IAIHttpClient` should also compile a smoke test without linking libcurl.
