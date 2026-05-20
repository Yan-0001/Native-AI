cmake_minimum_required(VERSION 3.16)
project(native_ai LANGUAGES CXX)

option(NATIVE_AI_BUILD_TESTS "Build Native AI tests" ON)
option(NATIVE_AI_USE_BUNDLED_JSON "Use the third_party/json submodule" ON)

add_library(native_ai
    http/AICurlHttpClient.cpp
    providers/openai_compatible/OpenAICompatibleProvider.cpp
    providers/anthropic/AnthropicProvider.cpp
    providers/gemini/GeminiProvider.cpp
    providers/catalog/AIProviderCatalog.cpp
    config/AIConfigLoader.cpp
)

target_compile_features(native_ai PUBLIC cxx_std_17)
target_include_directories(native_ai PUBLIC
    ${CMAKE_CURRENT_LIST_DIR}
)

if(NATIVE_AI_USE_BUNDLED_JSON AND EXISTS "${CMAKE_CURRENT_LIST_DIR}/third_party/json/single_include")
    target_include_directories(native_ai PUBLIC
        ${CMAKE_CURRENT_LIST_DIR}/third_party/json/single_include
    )
endif()

find_package(CURL)
if(CURL_FOUND)
    target_link_libraries(native_ai PUBLIC CURL::libcurl)
endif()

if(NATIVE_AI_BUILD_TESTS)
    enable_testing()
    add_executable(native_ai_tests
        tests/AIUnitTests.cpp
    )
    target_link_libraries(native_ai_tests PRIVATE native_ai)
    add_test(NAME native_ai_tests COMMAND native_ai_tests)
endif()
