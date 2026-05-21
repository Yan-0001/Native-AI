#!/usr/bin/env sh
set -eu

root_dir=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)
build_dir="$root_dir/build/host-tests"

rm -rf "$build_dir"
cmake -S "$root_dir" -B "$build_dir" -DNATIVE_AI_BUILD_TESTS=ON
cmake --build "$build_dir"
ctest --test-dir "$build_dir" --output-on-failure

c++ -std=c++26 -fno-exceptions -fno-rtti \
    -I"$root_dir" \
    -I"$root_dir/third_party/json/single_include" \
    "$root_dir/tests/AIUnitTests.cpp" \
    "$root_dir/providers/openai_compatible/OpenAICompatibleProvider.cpp" \
    "$root_dir/providers/anthropic/AnthropicProvider.cpp" \
    "$root_dir/providers/gemini/GeminiProvider.cpp" \
    "$root_dir/providers/catalog/AIProviderCatalog.cpp" \
    "$root_dir/config/AIConfigLoader.cpp" \
    -o "$build_dir/native_ai_noexceptions"

"$build_dir/native_ai_noexceptions"
