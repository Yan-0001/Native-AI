# Contributing

## Workflow

1. Initialize submodules.
2. Add tests before provider or routing behavior changes.
3. Keep changes scoped to the relevant module.
4. Run the local verification scripts.
5. Use Conventional Commits for commit messages.

```sh
git submodule update --init --recursive
./scripts/run-tests.sh
./scripts/check-no-project-leaks.sh
```

## Code Style

- Prefer small, focused headers and implementation files.
- Keep public types stable and documented through names and examples.
- Return `AIResult<T>` instead of throwing exceptions.
- Keep all sensitive values out of logs and error summaries.
- Isolate provider-specific wire formats inside provider adapters.

## Provider Additions

New providers should add:

- A descriptor in `providers/catalog/AIProviderCatalog.cpp`.
- A dedicated adapter only when OpenAI-compatible, Anthropic Messages, or Gemini
  GenerateContent formats are not enough.
- Unit tests for request serialization, response parsing, errors, and streaming
  events.
- Documentation in `docs/providers.md`.
