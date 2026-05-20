#pragma once

#include <string>
#include <vector>

namespace native_ai {

struct AISearchRequest {
    std::string query;
    int maxResults = 10;
};

struct AISearchResult {
    std::string title;
    std::string url;
    std::string snippet;
    double score = 0.0;
};

struct AISearchResponse {
    std::vector<AISearchResult> results;
};

} // namespace native_ai
