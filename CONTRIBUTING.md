# Contributing

## Workflow

1. Initialize submodules.
2. Add tests before provider or routing behavior changes.
3. Keep changes scoped to the relevant module.
4. Run the local verification scripts.
5. Push changes to `master` when publishing from the standalone repository.
6. Use Conventional Commits for commit messages.

```sh
git submodule update --init --recursive
./scripts/check-no-project-leaks.sh
./scripts/run-tests.sh
```

When Native AI is consumed as a submodule, commit and push inside this
repository first. The host repository should then update only the gitlink unless
its own build files also changed.

## Code Style

- Prefer small, focused headers and implementation files.
- Keep public types stable and documented through names and examples.
- Return `AIResult<T>` instead of throwing exceptions.
- Keep all sensitive values out of logs and error summaries.
- Isolate provider-specific wire formats inside provider adapters.
- Keep `core/` independent from transport, cloud signing, OAuth, and
  application-specific state.
- Keep generated build outputs and vendored dependency docs out of ordinary
  documentation refreshes.

## Provider Additions

New providers should add:

- A descriptor in `providers/catalog/AIProviderCatalog.cpp`.
- A dedicated adapter only when OpenAI-compatible, Anthropic Messages, or Gemini
  GenerateContent formats are not enough.
- Unit tests for request serialization, response parsing, errors, and streaming
  events.
- Documentation in `docs/providers.md`.

Provider metadata should describe capability hints and routing categories, not
guarantee account availability, regional policy, pricing, or legal suitability.
