#include <what3words/errors.hpp>

#include <sstream>
#include <utility>

namespace what3words {

TransportError::TransportError(TransportFailure failure, std::string message)
    : Error(std::move(message)), failure_(failure) {}

TransportFailure TransportError::failure() const noexcept { return failure_; }

HttpError::HttpError(long status_code, std::string message)
    : Error(std::move(message)), status_code_(status_code) {}

long HttpError::status_code() const noexcept { return status_code_; }

ApiError::ApiError(long status_code, std::string code, std::string message)
    : HttpError(status_code,
                [&code, &message] {
                    std::ostringstream output;
                    output << "what3words API error";
                    if (!code.empty()) {
                        output << " [" << code << ']';
                    }
                    if (!message.empty()) {
                        output << ": " << message;
                    }
                    return output.str();
                }()),
      code_(std::move(code)), api_message_(std::move(message)) {}

const std::string& ApiError::code() const noexcept { return code_; }

const std::string& ApiError::api_message() const noexcept { return api_message_; }

} // namespace what3words
