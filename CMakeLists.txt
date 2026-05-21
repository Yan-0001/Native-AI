cmake_minimum_required(VERSION 3.16)
project(NativeAI VERSION 0.1.0 LANGUAGES CXX)

option(NATIVE_AI_BUILD_TESTS "Build Native AI tests" ON)
option(NATIVE_AI_ENABLE_CURL_CLIENT "Build the optional libcurl HTTP client" ON)
set(NATIVE_AI_JSON_INCLUDE_DIR "" CACHE PATH "Host-provided nlohmann/json include directory")

include(GNUInstallDirs)
include(CMakePackageConfigHelpers)

set(NATIVE_AI_SOURCES
    providers/openai_compatible/OpenAICompatibleProvider.cpp
    providers/anthropic/AnthropicProvider.cpp
    providers/gemini/GeminiProvider.cpp
    providers/catalog/AIProviderCatalog.cpp
    config/AIConfigLoader.cpp
)

if(NATIVE_AI_ENABLE_CURL_CLIENT)
    list(APPEND NATIVE_AI_SOURCES
        http/AICurlHttpClient.cpp
    )
endif()

add_library(native_ai
    ${NATIVE_AI_SOURCES}
)
add_library(NativeAI::native_ai ALIAS native_ai)

target_compile_features(native_ai PUBLIC cxx_std_17)
target_include_directories(native_ai PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_LIST_DIR}>
    $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}/Native-AI>
)

set(NATIVE_AI_LINKS_NLOHMANN_PACKAGE OFF)
find_package(nlohmann_json QUIET CONFIG)
if(TARGET nlohmann_json::nlohmann_json)
    target_link_libraries(native_ai PUBLIC nlohmann_json::nlohmann_json)
    set(NATIVE_AI_LINKS_NLOHMANN_PACKAGE ON)
elseif(NATIVE_AI_JSON_INCLUDE_DIR)
    target_include_directories(native_ai PUBLIC
        $<BUILD_INTERFACE:${NATIVE_AI_JSON_INCLUDE_DIR}>
    )
else()
    message(FATAL_ERROR "Native-AI requires host-provided nlohmann/json. Install nlohmann_json or set NATIVE_AI_JSON_INCLUDE_DIR.")
endif()

if(NATIVE_AI_ENABLE_CURL_CLIENT)
    find_package(CURL REQUIRED)
    target_link_libraries(native_ai PUBLIC CURL::libcurl)
    target_compile_definitions(native_ai PUBLIC NATIVE_AI_ENABLE_CURL_CLIENT=1)
endif()

install(TARGETS native_ai
    EXPORT NativeAITargets
    ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR}
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)

install(DIRECTORY
    config core diagnostics embeddings http multimodal providers reranking retrieval routing tools
    DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}/Native-AI
    FILES_MATCHING PATTERN "*.hpp"
)

install(EXPORT NativeAITargets
    FILE NativeAITargets.cmake
    NAMESPACE NativeAI::
    DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/NativeAI
)

write_basic_package_version_file(
    ${CMAKE_CURRENT_BINARY_DIR}/NativeAIConfigVersion.cmake
    VERSION ${PROJECT_VERSION}
    COMPATIBILITY SameMajorVersion
)

configure_package_config_file(
    ${CMAKE_CURRENT_LIST_DIR}/cmake/NativeAIConfig.cmake.in
    ${CMAKE_CURRENT_BINARY_DIR}/NativeAIConfig.cmake
    INSTALL_DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/NativeAI
)

install(FILES
    ${CMAKE_CURRENT_BINARY_DIR}/NativeAIConfig.cmake
    ${CMAKE_CURRENT_BINARY_DIR}/NativeAIConfigVersion.cmake
    DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/NativeAI
)

if(NATIVE_AI_BUILD_TESTS)
    enable_testing()
    add_executable(native_ai_tests
        tests/AIUnitTests.cpp
    )
    target_link_libraries(native_ai_tests PRIVATE native_ai)
    add_test(NAME native_ai_tests COMMAND native_ai_tests)
endif()
