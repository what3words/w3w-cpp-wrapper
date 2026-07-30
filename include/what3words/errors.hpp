#pragma once

#include <stdexcept>
#include <string>

#include <what3words/export.hpp>

namespace what3words {

WHAT3WORDS_API_MSVC_WARNING_PUSH

class WHAT3WORDS_API Error : public std::runtime_error {
  public:
    using std::runtime_error::runtime_error;
};

class WHAT3WORDS_API InvalidArgumentError : public Error {
  public:
    using Error::Error;
};

enum class TransportFailure {
    network,
    timeout,
    tls,
};

class WHAT3WORDS_API TransportError : public Error {
  public:
    TransportError(TransportFailure failure, std::string message);

    [[nodiscard]] TransportFailure failure() const noexcept;

  private:
    TransportFailure failure_;
};

class WHAT3WORDS_API HttpError : public Error {
  public:
    HttpError(long status_code, std::string message);

    [[nodiscard]] long status_code() const noexcept;

  private:
    long status_code_;
};

class WHAT3WORDS_API ApiError : public HttpError {
  public:
    ApiError(long status_code, std::string code, std::string message);

    [[nodiscard]] const std::string& code() const noexcept;
    [[nodiscard]] const std::string& api_message() const noexcept;

  private:
    std::string code_;
    std::string api_message_;
};

class WHAT3WORDS_API ParseError : public Error {
  public:
    using Error::Error;
};

WHAT3WORDS_API_MSVC_WARNING_POP

} // namespace what3words
