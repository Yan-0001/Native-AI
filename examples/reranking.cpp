#include "../core/AI.hpp"

using namespace native_ai;

AIRerankRequest MakeRerankRequest() {
    AIRerankRequest request;
    request.model = "example-rerank-model";
    request.query = "portable native AI module";
    request.documents = {
        "A C++ provider registry with routing.",
        "A cooking recipe."
    };
    request.topK = 1;
    return request;
}
