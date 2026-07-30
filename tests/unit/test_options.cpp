#include <memory>
#include <string>

#include <catch2/catch_test_macros.hpp>

#include <what3words/api.hpp>

#include "fake_transport.hpp"

TEST_CASE("client supports direct API-key construction") {
    REQUIRE_NOTHROW(what3words::Client("key"));
    REQUIRE_THROWS_AS(what3words::Client(""), what3words::InvalidArgumentError);
}

TEST_CASE("client configuration rejects missing credentials and unsafe headers") {
    what3words::ClientConfig missing_key;
    REQUIRE_THROWS_AS(what3words::Client(missing_key), what3words::InvalidArgumentError);

    what3words::ClientConfig unsafe_header;
    unsafe_header.api_key = "key";
    unsafe_header.additional_headers["x-API-key"] = "replacement";
    REQUIRE_THROWS_AS(what3words::Client(unsafe_header), what3words::InvalidArgumentError);

    what3words::ClientConfig injected_header;
    injected_header.api_key = "key";
    injected_header.additional_headers["X-Trace"] = "value\r\nX-Injected: yes";
    REQUIRE_THROWS_AS(what3words::Client(injected_header), what3words::InvalidArgumentError);
}

TEST_CASE("client configuration passes custom headers, timeouts and user agent") {
    auto transport = std::make_shared<FakeTransport>();
    transport->enqueue({200, R"({"languages":[]})"});

    what3words::ClientConfig config;
    config.api_key = "key";
    config.base_url = "http://localhost:8080/v3/";
    config.connect_timeout = std::chrono::milliseconds(321);
    config.request_timeout = std::chrono::milliseconds(654);
    config.user_agent = "customer-app/2.0";
    config.additional_headers["X-Correlation-Id"] = "request-1";
    config.transport = transport;

    const what3words::Client client(config);
    static_cast<void>(client.available_languages());

    const auto& request = transport->last_request();
    REQUIRE(request.url == "http://localhost:8080/v3/available-languages");
    REQUIRE(request.connect_timeout == std::chrono::milliseconds(321));
    REQUIRE(request.request_timeout == std::chrono::milliseconds(654));
    REQUIRE(request.user_agent == "customer-app/2.0");
    REQUIRE(request.headers.at("X-Correlation-Id") == "request-1");
}

TEST_CASE("option builders validate stable API constraints") {
    REQUIRE_THROWS_AS(what3words::AutosuggestOptions{}.focus({91.0, 0.0}),
                      what3words::InvalidArgumentError);
    REQUIRE_THROWS_AS(what3words::AutosuggestOptions{}.number_of_results(0),
                      what3words::InvalidArgumentError);
    REQUIRE_THROWS_AS(what3words::AutosuggestOptions{}.number_of_focus_results(101),
                      what3words::InvalidArgumentError);
    REQUIRE_THROWS_AS(what3words::AutosuggestOptions{}.clip_to_countries({"G"}),
                      what3words::InvalidArgumentError);
    REQUIRE_THROWS_AS(what3words::AutosuggestOptions{}.clip_to_circle({{51.0, 0.0}, 0.0}),
                      what3words::InvalidArgumentError);
    REQUIRE_THROWS_AS(what3words::AutosuggestOptions{}.clip_to_polygon(
                          {{{0.0, 0.0}, {1.0, 1.0}, {2.0, 2.0}, {3.0, 3.0}}}),
                      what3words::InvalidArgumentError);
}

TEST_CASE("voice AutoSuggest requires an explicit language") {
    auto transport = std::make_shared<FakeTransport>();
    what3words::ClientConfig config;
    config.api_key = "key";
    config.transport = transport;
    const what3words::Client client(config);

    const auto options =
        what3words::AutosuggestOptions{}.input_type(what3words::InputType::generic_voice);
    REQUIRE_THROWS_AS(client.autosuggest("voice input", options), what3words::InvalidArgumentError);
    REQUIRE(transport->requests().empty());
}

TEST_CASE("coordinate and bounding-box validation accepts wrapped longitudes") {
    auto transport = std::make_shared<FakeTransport>();
    transport->enqueue({200, R"({"lines":[]})"});
    what3words::ClientConfig config;
    config.api_key = "key";
    config.transport = transport;
    const what3words::Client client(config);

    const what3words::Square square{{-4.0, 178.2}, {22.0, 195.4}};
    static_cast<void>(client.grid_section(square));
    REQUIRE(transport->last_request().url.find("bounding-box=-4%2C178.2%2C22%2C195.4") !=
            std::string::npos);
}
