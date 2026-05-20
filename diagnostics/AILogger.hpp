#pragma once

#include <functional>
#include <string>

namespace native_ai {

enum class AILogLevel {
    Debug,
    Info,
    Warning,
    Error
};

class AILogger {
public:
    using Sink = std::function<void(AILogLevel, const std::string&)>;

    void SetSink(Sink sink) {
        sink_ = std::move(sink);
    }

    void Log(AILogLevel level, const std::string& message) const {
        if (sink_) {
            sink_(level, message);
        }
    }

private:
    Sink sink_;
};

struct AIMetrics {
    long requestsStarted = 0;
    long requestsSucceeded = 0;
    long requestsFailed = 0;
    long retries = 0;
    long streamedEvents = 0;
};

} // namespace native_ai
