# Roadmap

Native AI is designed to grow by adding focused adapters without changing core
request models.

## Near Term

- Add native Azure OpenAI deployment URL helpers.
- Add AWS SigV4 request signing for direct Bedrock runtime calls.
- Add OAuth bearer-token injection helpers for Vertex AI and other cloud APIs.
- Add provider-specific model listing parsers where APIs expose stable formats.
- Add optional streaming transport helpers above `IAIHttpClient`.
- Add install/package smoke tests for the exported `NativeAI::native_ai`
  CMake target.
- Add Android NDK sample build coverage that consumes the submodule with
  nested `third_party/json` initialized.

## Provider Depth

- Split specialized non-chat APIs into dedicated adapters for speech, image,
  video, search, and reranking providers when their documented APIs are not
  OpenAI-compatible.
- Add request signing helpers only in provider-specific modules.
- Keep router and core interfaces unchanged as adapters deepen.

## Quality Gates

- Keep `scripts/run-tests.sh` green on Linux, Android-oriented C++ flags, and
  CI.
- Keep `scripts/check-no-project-leaks.sh` green so the repository remains
  neutral when embedded as a submodule.
- Add captured fixture tests before changing provider parsers.
- Keep generated outputs and secrets out of commits.
