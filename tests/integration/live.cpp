#include <algorithm>
#include <cstdlib>
#include <string>
#include <variant>

#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

#include <what3words/api.hpp>

namespace {

constexpr what3words::Coordinates known_coordinates{51.520847, -0.195521};
constexpr char known_words[] = "filled.count.soap";
constexpr char partial_words[] = "filled.count.so";

what3words::Client live_client() {
    const char* key = std::getenv("W3W_API_KEY");
    if (key == nullptr || std::string(key).empty()) {
        SKIP("W3W_API_KEY is not configured");
    }
    what3words::ClientConfig config;
    config.api_key = key;
    return what3words::Client(std::move(config));
}

void require_point_collection(const what3words::GeoJsonFeatureCollection& collection) {
    REQUIRE(collection.type == "FeatureCollection");
    REQUIRE_FALSE(collection.features.empty());

    for (const auto& feature : collection.features) {
        REQUIRE(feature.type == "Feature");
        REQUIRE(feature.geometry.type == "Point");
        REQUIRE(std::holds_alternative<what3words::GeoJsonPoint>(feature.geometry.coordinates));

        const auto& point = std::get<what3words::GeoJsonPoint>(feature.geometry.coordinates);
        REQUIRE(point.size() == 2);
        REQUIRE(point[0] >= -180.0);
        REQUIRE(point[0] <= 180.0);
        REQUIRE(point[1] >= -90.0);
        REQUIRE(point[1] <= 90.0);
    }
}

void require_known_suggestion(const what3words::Suggestion& suggestion) {
    REQUIRE(suggestion.words == known_words);
    REQUIRE(suggestion.country == "GB");
    REQUIRE(suggestion.language == "en");
    REQUIRE_FALSE(suggestion.nearest_place.empty());
    REQUIRE(suggestion.rank >= 1);
}

what3words::AutosuggestOptions one_result_options() {
    return what3words::AutosuggestOptions{}.language("en").number_of_results(1);
}

} // namespace

TEST_CASE("live languages response contains a usable English entry", "[live]") {
    const auto languages = live_client().available_languages().languages;

    REQUIRE(languages.size() > 10);
    const auto english =
        std::find_if(languages.begin(), languages.end(),
                     [](const what3words::Language& language) { return language.code == "en"; });
    REQUIRE(english != languages.end());
    REQUIRE_FALSE(english->name.empty());
    REQUIRE_FALSE(english->native_name.empty());
}

TEST_CASE("live address conversions round trip with complete typed fields", "[live]") {
    const auto client = live_client();
    const auto address = client.convert_to_coordinates(known_words);

    REQUIRE(address.words == known_words);
    REQUIRE(address.country == "GB");
    REQUIRE(address.language == "en");
    REQUIRE_FALSE(address.nearest_place.empty());
    REQUIRE(address.map_url == "https://w3w.co/filled.count.soap");
    REQUIRE(address.coordinates.lat == Catch::Approx(known_coordinates.lat).margin(0.000001));
    REQUIRE(address.coordinates.lng == Catch::Approx(known_coordinates.lng).margin(0.000001));
    REQUIRE(address.square.southwest.lat <= address.coordinates.lat);
    REQUIRE(address.square.southwest.lng <= address.coordinates.lng);
    REQUIRE(address.square.northeast.lat >= address.coordinates.lat);
    REQUIRE(address.square.northeast.lng >= address.coordinates.lng);

    const auto reverse = client.convert_to_3wa(address.coordinates);
    REQUIRE(reverse.words == known_words);
    REQUIRE(reverse.coordinates.lat == Catch::Approx(address.coordinates.lat).margin(0.000001));
    REQUIRE(reverse.coordinates.lng == Catch::Approx(address.coordinates.lng).margin(0.000001));

    const auto french =
        client.convert_to_3wa(known_coordinates, what3words::ConvertTo3waOptions{}.language("fr"));
    REQUIRE(french.language == "fr");
    REQUIRE(std::count(french.words.begin(), french.words.end(), '.') == 2);
}

TEST_CASE("live address GeoJSON variants contain valid point features", "[live]") {
    const auto client = live_client();
    const auto by_words = client.convert_to_coordinates_geojson(known_words);
    const auto by_coordinates = client.convert_to_3wa_geojson(known_coordinates);

    require_point_collection(by_words);
    require_point_collection(by_coordinates);
    REQUIRE(by_words.features.size() == 1);
    REQUIRE(by_coordinates.features.size() == 1);

    const auto words = by_words.features.front().properties.find("words");
    REQUIRE(words != by_words.features.front().properties.end());
    REQUIRE(std::holds_alternative<std::string>(words->second));
    REQUIRE(std::get<std::string>(words->second) == known_words);
}

TEST_CASE("live AutoSuggest applies focus and geographic clipping", "[live]") {
    const auto client = live_client();

    auto focused_options = one_result_options();
    focused_options.focus(known_coordinates)
        .number_of_focus_results(1)
        .clip_to_countries({"gb"})
        .prefer_land(true);
    const auto focused = client.autosuggest(partial_words, focused_options);
    REQUIRE(focused.suggestions.size() == 1);
    require_known_suggestion(focused.suggestions.front());
    REQUIRE(focused.suggestions.front().distance_to_focus_km.has_value());

    auto circle_options = one_result_options();
    circle_options.clip_to_circle({known_coordinates, 1.0});
    const auto circle = client.autosuggest(partial_words, circle_options);
    REQUIRE(circle.suggestions.size() == 1);
    require_known_suggestion(circle.suggestions.front());

    auto box_options = one_result_options();
    box_options.clip_to_bounding_box({{51.51, -0.21}, {51.53, -0.18}});
    const auto box = client.autosuggest(partial_words, box_options);
    REQUIRE(box.suggestions.size() == 1);
    require_known_suggestion(box.suggestions.front());

    auto polygon_options = one_result_options();
    polygon_options.clip_to_polygon(
        {{{51.51, -0.21}, {51.51, -0.18}, {51.53, -0.18}, {51.53, -0.21}, {51.51, -0.21}}});
    const auto polygon = client.autosuggest(partial_words, polygon_options);
    REQUIRE(polygon.suggestions.size() == 1);
    require_known_suggestion(polygon.suggestions.front());
}

TEST_CASE("live AutoSuggest with coordinates returns complete typed results", "[live]") {
    const auto client = live_client();

    auto options = one_result_options();
    options.focus(known_coordinates);
    const auto with_coordinates = client.autosuggest_with_coordinates(partial_words, options);
    REQUIRE(with_coordinates.suggestions.size() == 1);

    const auto& suggestion = with_coordinates.suggestions.front();
    REQUIRE(suggestion.words == known_words);
    REQUIRE(suggestion.country == "GB");
    REQUIRE(suggestion.coordinates.lat == Catch::Approx(known_coordinates.lat).margin(0.000001));
    REQUIRE(suggestion.coordinates.lng == Catch::Approx(known_coordinates.lng).margin(0.000001));
    REQUIRE(suggestion.map_url == "https://w3w.co/filled.count.soap");
}

TEST_CASE("live grid JSON and GeoJSON variants contain usable lines", "[live]") {
    const auto client = live_client();
    const what3words::BoundingBox box{{52.207988, 0.116126}, {52.208867, 0.117540}};

    const auto grid = client.grid_section(box);
    REQUIRE_FALSE(grid.lines.empty());
    for (const auto& line : grid.lines) {
        REQUIRE(line.start.lat >= box.southwest.lat);
        REQUIRE(line.start.lat <= box.northeast.lat);
        REQUIRE(line.end.lat >= box.southwest.lat);
        REQUIRE(line.end.lat <= box.northeast.lat);
    }

    const auto geojson = client.grid_section_geojson(box);
    REQUIRE(geojson.type == "FeatureCollection");
    REQUIRE_FALSE(geojson.features.empty());
    REQUIRE(geojson.features.front().geometry.type == "MultiLineString");
    REQUIRE(std::holds_alternative<what3words::GeoJsonMultiLineString>(
        geojson.features.front().geometry.coordinates));
    REQUIRE_FALSE(
        std::get<what3words::GeoJsonMultiLineString>(geojson.features.front().geometry.coordinates)
            .empty());
}

TEST_CASE("live API-backed validation and authentication errors are safe", "[live]") {
    const auto client = live_client();
    REQUIRE(client.is_valid_3wa(known_words));
    REQUIRE_FALSE(client.is_valid_3wa("not a three word address"));

    constexpr char invalid_key[] = "definitely-invalid-api-key";
    what3words::ClientConfig invalid_config;
    invalid_config.api_key = invalid_key;
    const what3words::Client invalid_client(std::move(invalid_config));

    try {
        static_cast<void>(invalid_client.available_languages());
        FAIL("an invalid key unexpectedly authenticated");
    } catch (const what3words::ApiError& error) {
        REQUIRE((error.status_code() == 401 || error.status_code() == 403));
        REQUIRE_FALSE(error.code().empty());
        REQUIRE(std::string(error.what()).find(invalid_key) == std::string::npos);
    }
}
