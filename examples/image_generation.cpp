#include "../core/AI.hpp"

using namespace native_ai;

ImageGenerationRequest MakeImageGenerationRequest() {
    ImageGenerationRequest request;
    request.model = "example-image-model";
    request.prompt = "A clean product render on a white background.";
    request.mimeType = "image/png";
    request.width = 1024;
    request.height = 1024;
    return request;
}
