#include "detail.hpp"

#include <algorithm>
#include <array>
#include <limits>
#include <memory>
#include <string>

#include <curl/curl.h>

#include <what3words/errors.hpp>

namespace what3words::detail {
namespace {

class CurlGlobal {
  public:
    CurlGlobal() {
        const CURLcode code = curl_global_init(CURL_GLOBAL_DEFAULT);
        if (code != CURLE_OK) {
            throw TransportError(TransportFailure::network, "failed to initialise libcurl");
        }
    }

    ~CurlGlobal() { curl_global_cleanup(); }

    CurlGlobal(const CurlGlobal&) = delete;
    CurlGlobal& operator=(const CurlGlobal&) = delete;
};

CurlGlobal& curl_global() {
    static CurlGlobal global;
    return global;
}

struct CurlHandleDeleter {
    void operator()(CURL* handle) const noexcept { curl_easy_cleanup(handle); }
};

struct CurlHeadersDeleter {
    void operator()(curl_slist* headers) const noexcept { curl_slist_free_all(headers); }
};

using CurlHandle = std::unique_ptr<CURL, CurlHandleDeleter>;
using CurlHeaders = std::unique_ptr<curl_slist, CurlHeadersDeleter>;

std::size_t write_body(char* data, std::size_t size, std::size_t count, void* destination) {
    const auto bytes = size * count;
    static_cast<std::string*>(destination)->append(data, bytes);
    return bytes;
}

long duration_to_long(std::chrono::milliseconds value) {
    const auto count = value.count();
    if (count > (std::numeric_limits<long>::max)()) {
        return (std::numeric_limits<long>::max)();
    }
    return static_cast<long>(count);
}

TransportFailure classify_failure(CURLcode code) {
    switch (code) {
    case CURLE_OPERATION_TIMEDOUT:
        return TransportFailure::timeout;
    case CURLE_SSL_CONNECT_ERROR:
    case CURLE_PEER_FAILED_VERIFICATION:
    case CURLE_SSL_CERTPROBLEM:
    case CURLE_SSL_ISSUER_ERROR:
    case CURLE_SSL_CACERT_BADFILE:
        return TransportFailure::tls;
    default:
        return TransportFailure::network;
    }
}

class CurlTransport final : public Transport {
  public:
    HttpResponse get(const HttpRequest& request) const override {
        static_cast<void>(curl_global());

        CurlHandle handle(curl_easy_init());
        if (!handle) {
            throw TransportError(TransportFailure::network, "failed to create an HTTP request");
        }

        std::string body;
        std::array<char, CURL_ERROR_SIZE> error_buffer{};
        curl_slist* raw_headers = nullptr;
        for (const auto& [name, value] : request.headers) {
            const std::string header = name + ": " + value;
            curl_slist* next = curl_slist_append(raw_headers, header.c_str());
            if (next == nullptr) {
                curl_slist_free_all(raw_headers);
                throw TransportError(TransportFailure::network, "failed to allocate HTTP headers");
            }
            raw_headers = next;
        }
        CurlHeaders headers(raw_headers);

        curl_easy_setopt(handle.get(), CURLOPT_URL, request.url.c_str());
        curl_easy_setopt(handle.get(), CURLOPT_HTTPGET, 1L);
        curl_easy_setopt(handle.get(), CURLOPT_HTTPHEADER, headers.get());
        curl_easy_setopt(handle.get(), CURLOPT_USERAGENT, request.user_agent.c_str());
        curl_easy_setopt(handle.get(), CURLOPT_CONNECTTIMEOUT_MS,
                         duration_to_long(request.connect_timeout));
        curl_easy_setopt(handle.get(), CURLOPT_TIMEOUT_MS,
                         duration_to_long(request.request_timeout));
        curl_easy_setopt(handle.get(), CURLOPT_FOLLOWLOCATION, 1L);
        curl_easy_setopt(handle.get(), CURLOPT_MAXREDIRS, 5L);
        curl_easy_setopt(handle.get(), CURLOPT_NOSIGNAL, 1L);
        curl_easy_setopt(handle.get(), CURLOPT_ACCEPT_ENCODING, "");
        curl_easy_setopt(handle.get(), CURLOPT_SSL_VERIFYPEER, 1L);
        curl_easy_setopt(handle.get(), CURLOPT_SSL_VERIFYHOST, 2L);
        curl_easy_setopt(handle.get(), CURLOPT_ERRORBUFFER, error_buffer.data());
        curl_easy_setopt(handle.get(), CURLOPT_WRITEFUNCTION, &write_body);
        curl_easy_setopt(handle.get(), CURLOPT_WRITEDATA, &body);
#if LIBCURL_VERSION_NUM >= 0x075500
        curl_easy_setopt(handle.get(), CURLOPT_PROTOCOLS_STR, "http,https");
        curl_easy_setopt(handle.get(), CURLOPT_REDIR_PROTOCOLS_STR, "http,https");
#else
        curl_easy_setopt(handle.get(), CURLOPT_PROTOCOLS, CURLPROTO_HTTP | CURLPROTO_HTTPS);
        curl_easy_setopt(handle.get(), CURLOPT_REDIR_PROTOCOLS, CURLPROTO_HTTP | CURLPROTO_HTTPS);
#endif

        const CURLcode code = curl_easy_perform(handle.get());
        if (code != CURLE_OK) {
            const std::string message = error_buffer.front() != '\0'
                                            ? std::string(error_buffer.data())
                                            : std::string(curl_easy_strerror(code));
            throw TransportError(classify_failure(code), "HTTP request failed: " + message);
        }

        long status_code = 0;
        curl_easy_getinfo(handle.get(), CURLINFO_RESPONSE_CODE, &status_code);
        return {status_code, std::move(body)};
    }
};

} // namespace

std::shared_ptr<Transport> make_curl_transport() { return std::make_shared<CurlTransport>(); }

} // namespace what3words::detail
