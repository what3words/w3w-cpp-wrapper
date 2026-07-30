#pragma once

#include <chrono>
#include <map>
#include <string>

#include <what3words/export.hpp>

namespace what3words {

struct HttpRequest {
    std::string url;
    std::map<std::string, std::string> headers;
    std::string user_agent;
    std::chrono::milliseconds connect_timeout{5000};
    std::chrono::milliseconds request_timeout{10000};
};

struct HttpResponse {
    long status_code{0};
    std::string body;
};

class WHAT3WORDS_API Transport {
  public:
    virtual ~Transport() = default;
    [[nodiscard]] virtual HttpResponse get(const HttpRequest& request) const = 0;
};

} // namespace what3words
