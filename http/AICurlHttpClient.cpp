#include "AICurlHttpClient.hpp"

#include <algorithm>
#include <atomic>
#include <cctype>
#include <mutex>

#include <curl/curl.h>

namespace native_ai {
namespace {

constexpr size_t kMaxResponseBytes = 16 * 1024 * 1024;

size_t WriteToString(char* data, size_t size, size_t nmemb, void* userData) {
    size_t bytes = size * nmemb;
    auto* output = static_cast<std::string*>(userData);
    if (!output || output->size() + bytes > kMaxResponseBytes) {
        return 0;
    }

    output->append(data, bytes);
    return bytes;
}

size_t HeaderToMap(char* data, size_t size, size_t nmemb, void* userData) {
    size_t bytes = size * nmemb;
    auto* headers = static_cast<std::map<std::string, std::string>*>(userData);
    if (!headers || bytes == 0) {
        return bytes;
    }

    std::string line(data, bytes);
    while (!line.empty() && (line.back() == '\r' || line.back() == '\n')) {
        line.pop_back();
    }

    size_t colon = line.find(':');
    if (colon == std::string::npos) {
        return bytes;
    }

    std::string key = line.substr(0, colon);
    std::string value = line.substr(colon + 1);
    while (!value.empty() && std::isspace(static_cast<unsigned char>(value.front()))) {
        value.erase(value.begin());
    }
    (*headers)[key] = value;
    return bytes;
}

AIErrorCode ClassifyCurlError(CURLcode code) {
    switch (code) {
        case CURLE_OPERATION_TIMEDOUT:
            return AIErrorCode::Timeout;
        case CURLE_COULDNT_RESOLVE_HOST:
        case CURLE_COULDNT_CONNECT:
        case CURLE_RECV_ERROR:
        case CURLE_SEND_ERROR:
        case CURLE_GOT_NOTHING:
            return AIErrorCode::Network;
        default:
            return AIErrorCode::Http;
    }
}

AIResult<int> EnsureCurlGlobalInit() {
    static std::once_flag once;
    static CURLcode initCode = CURLE_FAILED_INIT;
    std::call_once(once, []() {
        initCode = curl_global_init(CURL_GLOBAL_DEFAULT);
    });

    if (initCode != CURLE_OK) {
        return AIResult<int>::Failure(MakeError(
            AIErrorCode::Http,
            "http",
            curl_easy_strerror(initCode)));
    }

    return AIResult<int>::Success(0);
}

} // namespace

AIResult<HttpResponse> AICurlHttpClient::Execute(const HttpRequest& request) {
    auto init = EnsureCurlGlobalInit();
    if (!init.ok) {
        return AIResult<HttpResponse>::Failure(init.error);
    }

    CURL* curl = curl_easy_init();
    if (!curl) {
        return AIResult<HttpResponse>::Failure(MakeError(
            AIErrorCode::Http,
            "http",
            "curl_easy_init failed"));
    }

    HttpResponse response;
    struct curl_slist* headerList = nullptr;
    for (const auto& [key, value] : request.headers) {
        std::string header = key + ": " + value;
        headerList = curl_slist_append(headerList, header.c_str());
    }

    char errorBuffer[CURL_ERROR_SIZE] = {};
    curl_easy_setopt(curl, CURLOPT_URL, request.url.c_str());
    curl_easy_setopt(curl, CURLOPT_HTTPHEADER, headerList);
    curl_easy_setopt(curl, CURLOPT_USERAGENT, "native-ai/1.0");
    curl_easy_setopt(curl, CURLOPT_ACCEPT_ENCODING, "");
    curl_easy_setopt(curl, CURLOPT_FOLLOWLOCATION, 1L);
    curl_easy_setopt(curl, CURLOPT_MAXREDIRS, 3L);
    curl_easy_setopt(curl, CURLOPT_CONNECTTIMEOUT_MS, std::max(1000, request.timeoutMs));
    curl_easy_setopt(curl, CURLOPT_TIMEOUT_MS, std::max(1000, request.timeoutMs));
    curl_easy_setopt(curl, CURLOPT_NOSIGNAL, 1L);
    curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, WriteToString);
    curl_easy_setopt(curl, CURLOPT_WRITEDATA, &response.body);
    curl_easy_setopt(curl, CURLOPT_HEADERFUNCTION, HeaderToMap);
    curl_easy_setopt(curl, CURLOPT_HEADERDATA, &response.headers);
    curl_easy_setopt(curl, CURLOPT_ERRORBUFFER, errorBuffer);

    if (request.method == "POST") {
        curl_easy_setopt(curl, CURLOPT_POST, 1L);
        curl_easy_setopt(curl, CURLOPT_POSTFIELDS, request.body.c_str());
        curl_easy_setopt(curl, CURLOPT_POSTFIELDSIZE, request.body.size());
    } else if (request.method != "GET") {
        curl_easy_setopt(curl, CURLOPT_CUSTOMREQUEST, request.method.c_str());
        if (!request.body.empty()) {
            curl_easy_setopt(curl, CURLOPT_POSTFIELDS, request.body.c_str());
            curl_easy_setopt(curl, CURLOPT_POSTFIELDSIZE, request.body.size());
        }
    }

    CURLcode code = curl_easy_perform(curl);
    curl_easy_getinfo(curl, CURLINFO_RESPONSE_CODE, &response.httpStatus);

    curl_slist_free_all(headerList);
    curl_easy_cleanup(curl);

    if (code != CURLE_OK) {
        std::string message = errorBuffer[0] ? errorBuffer : curl_easy_strerror(code);
        return AIResult<HttpResponse>::Failure(MakeError(
            ClassifyCurlError(code),
            "http",
            message,
            response.httpStatus));
    }

    return AIResult<HttpResponse>::Success(response);
}

} // namespace native_ai
