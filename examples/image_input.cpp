#include "../core/AI.hpp"

using namespace native_ai;

AIChatRequest MakeImageInputRequest() {
    AIChatRequest request;
    request.model = "example-vision-model";
    AIMessage message;
    message.role = AIRole::User;
    message.parts.push_back(AIContentPart::Text("Describe this image."));
    message.parts.push_back(AIContentPart::ImageUrl("https://example.com/image.png"));
    request.messages.push_back(message);
    return request;
}
