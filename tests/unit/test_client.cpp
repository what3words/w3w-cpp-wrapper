#include <fstream>
#include <memory>
#include <sstream>
#include <string>
#include <variant>

#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

#include <what3words/api.hpp>

#include "fake_transport.hpp"

namespace {

std::string fixture(const std::string& name) {
    const std::string path = std::string(W3W_TEST_FIXTURE_DIR) + '/' + name;
    std::ifstream input(path, std::ios::binary);
    if (!input) {
        throw std::runtime_error("could not open fixture: " + path);
    }
    std::ostringstream contents;
    contents << input.rdbuf();
    return contents.str();
}

what3words::Client client_with(const std::shared_ptr<FakeTransport>& transport,
                               const std::string& api_key = "test-api-key") {
    what3words::ClientConfig config;
    config.api_key = api_key;
    config.base_url = "https://example.test/v3/";
    config.transport = transport;
    return what3words::Client(std::move(config));
}

} // namespace

TEST_CASE("convert to coordinates sends header authentication and parses an address") {
    auto transport = std::make_shared<FakeTransport>();
    transport->enqueue({200, fixture("address.json")});
    const auto client = client_with(transport);

    const auto result = client.convert_to_coordinates("filled.count.soap");

    REQUIRE(result.words == "filled.count.soap");
    REQUIRE(result.country == "GB");
    REQUIRE(result.coordinates.lat == Catch::Approx(51.520847));
    REQUIRE(result.coordinates.lng == Catch::Approx(-0.195521));
    REQUIRE_FALSE(result.locale.has_value());

    const auto& request = transport->last_request();
    REQUIRE(request.url == "https://example.test/v3/convert-to-coordinates"
                           "?words=filled.count.soap&format=json");
    REQUIRE(request.headers.at("X-Api-Key") == "test-api-key");
    REQUIRE(request.headers.at("X-W3W-Wrapper") == "what3words-cpp/1.0.0");
    REQUIRE(request.url.find("test-api-key") == std::string::npos);
}

TEST_CASE("convert to 3wa includes language and locale options") {
    auto transport = std::make_shared<FakeTransport>();
    transport->enqueue({200, fixture("address.json")});
    const auto client = client_with(transport);

    const auto options = what3words::ConvertTo3waOptions{}.language("mn_la").locale("mn_la");
    const auto result = client.convert_to_3wa({51.520847, -0.195521}, options);

    REQUIRE(result.words == "filled.count.soap");
    REQUIRE(transport->last_request().url == "https://example.test/v3/convert-to-3wa"
                                             "?coordinates=51.520847%2C-0.195521"
                                             "&language=mn_la&locale=mn_la&format=json");
}

TEST_CASE("AutoSuggest serialises every public option") {
    auto transport = std::make_shared<FakeTransport>();
    transport->enqueue({200, fixture("autosuggest.json")});
    const auto client = client_with(transport);

    const auto options =
        what3words::AutosuggestOptions{}
            .focus({51.4243877, -0.3474524})
            .number_of_focus_results(2)
            .clip_to_countries({"gb", "DE"})
            .clip_to_circle({{51.4, -0.3}, 10.0})
            .clip_to_bounding_box({{50.0, -2.0}, {53.12, 2.34}})
            .clip_to_polygon(
                {{{51.521, -0.343}, {52.6, 2.3324}, {54.234, 8.343}, {51.521, -0.343}}})
            .language("en")
            .locale("en")
            .input_type(what3words::InputType::generic_voice)
            .number_of_results(5)
            .prefer_land(false);

    const auto result = client.autosuggest("filled.count.so", options);

    REQUIRE(result.suggestions.size() == 1);
    REQUIRE(result.suggestions.front().rank == 1);
    REQUIRE(transport->last_request().url ==
            "https://example.test/v3/autosuggest"
            "?input=filled.count.so"
            "&focus=51.4243877%2C-0.3474524"
            "&n-focus-results=2"
            "&clip-to-country=GB%2CDE"
            "&clip-to-circle=51.4%2C-0.3%2C10"
            "&clip-to-bounding-box=50%2C-2%2C53.12%2C2.34"
            "&clip-to-polygon=51.521%2C-0.343%2C52.6%2C2.3324%2C54.234%2C8.343%2C51.521%2C-0.343"
            "&language=en&locale=en&input-type=generic-voice"
            "&n-results=5&prefer-land=false&format=json");
}

TEST_CASE("AutoSuggest with coordinates parses coordinate-specific fields") {
    auto transport = std::make_shared<FakeTransport>();
    transport->enqueue({200, fixture("autosuggest_with_coordinates.json")});
    const auto client = client_with(transport);

    const auto result = client.autosuggest_with_coordinates("filled.count.so");

    REQUIRE(result.suggestions.size() == 1);
    REQUIRE(result.suggestions.front().coordinates.lat == Catch::Approx(51.520847));
    REQUIRE(result.suggestions.front().map_url == "https://w3w.co/filled.count.soap");
    REQUIRE(transport->last_request().url == "https://example.test/v3/autosuggest-with-coordinates"
                                             "?input=filled.count.so&format=json");
}

TEST_CASE("grid section and available languages parse typed responses") {
    auto transport = std::make_shared<FakeTransport>();
    transport->enqueue({200, fixture("grid.json")});
    transport->enqueue({200, fixture("languages.json")});
    const auto client = client_with(transport);

    const auto grid = client.grid_section({{52.207988, 0.116126}, {52.208867, 0.117540}});
    const auto languages = client.available_languages();

    REQUIRE(grid.lines.size() == 1);
    REQUIRE(grid.lines.front().start.lng == Catch::Approx(0.116126));
    REQUIRE(languages.languages.size() == 2);
    REQUIRE(languages.languages.front().locales.size() == 1);
    REQUIRE(languages.languages.front().locales.front().code == "mn_cy");
    REQUIRE(transport->requests().front().url ==
            "https://example.test/v3/grid-section"
            "?bounding-box=52.207988%2C0.116126%2C52.208867%2C0.11754"
            "&format=json");
    REQUIRE(transport->requests().back().url == "https://example.test/v3/available-languages");
}

TEST_CASE("GeoJSON methods parse point and multi-line geometries") {
    auto transport = std::make_shared<FakeTransport>();
    transport->enqueue({200, fixture("address_geojson.json")});
    transport->enqueue({200, fixture("grid_geojson.json")});
    const auto client = client_with(transport);

    const auto address = client.convert_to_coordinates_geojson("filled.count.soap");
    const auto grid = client.grid_section_geojson({{52.207988, 0.116126}, {52.208867, 0.117540}});

    REQUIRE(address.type == "FeatureCollection");
    REQUIRE(address.features.size() == 1);
    REQUIRE(address.features.front().geometry.type == "Point");
    const auto& point =
        std::get<what3words::GeoJsonPoint>(address.features.front().geometry.coordinates);
    REQUIRE(point.at(0) == Catch::Approx(-0.195521));
    REQUIRE(std::get<std::string>(address.features.front().properties.at("words")) ==
            "filled.count.soap");

    REQUIRE(grid.features.size() == 1);
    const auto& lines =
        std::get<what3words::GeoJsonMultiLineString>(grid.features.front().geometry.coordinates);
    REQUIRE(lines.front().size() == 2);
    REQUIRE(transport->requests().front().url.find("format=geojson") != std::string::npos);
    REQUIRE(transport->requests().back().url.find("format=geojson") != std::string::npos);
}

TEST_CASE("structured and unstructured HTTP failures have distinct errors") {
    auto transport = std::make_shared<FakeTransport>();
    transport->enqueue({400, fixture("api_error.json")});
    transport->enqueue({503, "service unavailable"});
    const auto client = client_with(transport, "secret-value");

    try {
        static_cast<void>(client.convert_to_coordinates("not.words"));
        FAIL("expected an ApiError");
    } catch (const what3words::ApiError& error) {
        REQUIRE(error.status_code() == 400);
        REQUIRE(error.code() == "BadWords");
        REQUIRE(error.api_message() == "words must be a valid 3 word address");
        REQUIRE(std::string(error.what()).find("secret-value") == std::string::npos);
    }

    try {
        static_cast<void>(client.available_languages());
        FAIL("expected an HttpError");
    } catch (const what3words::HttpError& error) {
        REQUIRE(error.status_code() == 503);
        REQUIRE(std::string(error.what()).find("503") != std::string::npos);
    }
}

TEST_CASE("malformed successful responses produce a ParseError") {
    auto transport = std::make_shared<FakeTransport>();
    transport->enqueue({200, R"({"country":"GB"})"});
    const auto client = client_with(transport);

    REQUIRE_THROWS_AS(client.convert_to_coordinates("filled.count.soap"), what3words::ParseError);
}

TEST_CASE("is_valid_3wa performs a one-result AutoSuggest validation") {
    auto transport = std::make_shared<FakeTransport>();
    transport->enqueue({200, fixture("autosuggest.json")});
    const auto client = client_with(transport);

    REQUIRE(client.is_valid_3wa("///filled.count.soap"));
    REQUIRE(transport->last_request().url ==
            "https://example.test/v3/autosuggest"
            "?input=%2F%2F%2Ffilled.count.soap&n-results=1&format=json");
}
