#include "../core/AI.hpp"

using namespace native_ai;

AIEmbeddingRequest MakeEmbeddingRequest() {
    AIEmbeddingRequest request;
    request.model = "example-embedding-model";
    request.inputs = {
        "first document",
        "second document"
    };
    return request;
}
