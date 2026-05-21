#!/usr/bin/env sh
set -eu

root_dir=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)
build_dir="$root_dir/build/host-tests"
json_include_dir=${NATIVE_AI_JSON_INCLUDE_DIR:-}

if [ -e "$root_dir/third_party" ]; then
    echo "Native-AI must not vendor third-party dependencies; provide json/curl from the host build." >&2
    exit 1
fi

if [ -f "$root_dir/.gitmodules" ]; then
    echo "Native-AI must not declare nested submodules; provide dependencies from the host repository." >&2
    exit 1
fi

if [ -z "$json_include_dir" ] && [ -d "$root_dir/../json/single_include" ]; then
    json_include_dir="$root_dir/../json/single_include"
fi

rm -rf "$build_dir"
if [ -n "$json_include_dir" ]; then
    cmake -S "$root_dir" -B "$build_dir" -DNATIVE_AI_BUILD_TESTS=ON -DNATIVE_AI_JSON_INCLUDE_DIR="$json_include_dir"
else
    cmake -S "$root_dir" -B "$build_dir" -DNATIVE_AI_BUILD_TESTS=ON
fi
cmake --build "$build_dir"
ctest --test-dir "$build_dir" --output-on-failure

if [ -n "$json_include_dir" ]; then
    c++ -std=c++26 -fno-exceptions -fno-rtti \
        -I"$root_dir" \
        -I"$json_include_dir" \
        "$root_dir/tests/AIUnitTests.cpp" \
        "$root_dir/providers/openai_compatible/OpenAICompatibleProvider.cpp" \
        "$root_dir/providers/anthropic/AnthropicProvider.cpp" \
        "$root_dir/providers/gemini/GeminiProvider.cpp" \
        "$root_dir/providers/catalog/AIProviderCatalog.cpp" \
        "$root_dir/config/AIConfigLoader.cpp" \
        -o "$build_dir/native_ai_noexceptions"
else
    c++ -std=c++26 -fno-exceptions -fno-rtti \
        -I"$root_dir" \
        "$root_dir/tests/AIUnitTests.cpp" \
        "$root_dir/providers/openai_compatible/OpenAICompatibleProvider.cpp" \
        "$root_dir/providers/anthropic/AnthropicProvider.cpp" \
        "$root_dir/providers/gemini/GeminiProvider.cpp" \
        "$root_dir/providers/catalog/AIProviderCatalog.cpp" \
        "$root_dir/config/AIConfigLoader.cpp" \
        -o "$build_dir/native_ai_noexceptions"
fi

"$build_dir/native_ai_noexceptions"
