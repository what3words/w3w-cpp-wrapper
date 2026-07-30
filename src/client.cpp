#include <what3words/client.hpp>

#include <algorithm>
#include <cctype>
#include <sstream>
#include <utility>

#include <what3words/errors.hpp>
#include <what3words/version.hpp>

#include "detail.hpp"

namespace what3words {
namespace {

std::string lower_ascii(std::string value) {
    std::transform(value.begin(), value.end(), value.begin(), [](unsigned char character) {
        return static_cast<char>(std::tolower(character));
    });
    return value;
}

bool contains_line_break(const std::string& value) {
    return value.find('\r') != std::string::npos || value.find('\n') != std::string::npos;
}

std::string default_user_agent() { return "what3words-cpp/" + std::string(version); }

void validate_and_normalise(ClientConfig& config) {
    if (config.api_key.empty()) {
        throw InvalidArgumentError("API key must not be empty");
    }
    if (contains_line_break(config.api_key)) {
        throw InvalidArgumentError("API key contains invalid characters");
    }
    if (config.base_url.empty()) {
        throw InvalidArgumentError("base URL must not be empty");
    }
    if (config.base_url.rfind("https://", 0) != 0 && config.base_url.rfind("http://", 0) != 0) {
        throw InvalidArgumentError("base URL must use HTTP or HTTPS");
    }
    if (config.base_url.find('?') != std::string::npos ||
        config.base_url.find('#') != std::string::npos) {
        throw InvalidArgumentError("base URL must not contain a query or fragment");
    }
    while (!config.base_url.empty() && config.base_url.back() == '/') {
        config.base_url.pop_back();
    }
    if (config.connect_timeout.count() <= 0 || config.request_timeout.count() <= 0) {
        throw InvalidArgumentError("HTTP timeouts must be positive");
    }
    if (config.user_agent.empty()) {
        config.user_agent = default_user_agent();
    }
    if (contains_line_break(config.user_agent)) {
        throw InvalidArgumentError("user agent contains invalid characters");
    }

    for (const auto& [name, value_text] : config.additional_headers) {
        if (name.empty() || contains_line_break(name) || contains_line_break(value_text)) {
            throw InvalidArgumentError("additional HTTP header contains invalid characters");
        }
        const std::string normalised_name = lower_ascii(name);
        if (normalised_name == "x-api-key" || normalised_name == "user-agent" ||
            normalised_name == "x-w3w-wrapper") {
            throw InvalidArgumentError(
                "additional headers cannot override authentication or wrapper headers");
        }
    }
}

std::string perform_get(const ClientConfig& config, const std::string& path,
                        const detail::Query& query) {
    HttpRequest request;
    request.url = detail::append_query(config.base_url, path, query);
    request.headers = config.additional_headers;
    request.headers["Accept"] = "application/json";
    request.headers["X-Api-Key"] = config.api_key;
    request.headers["X-W3W-Wrapper"] = config.user_agent;
    request.user_agent = config.user_agent;
    request.connect_timeout = config.connect_timeout;
    request.request_timeout = config.request_timeout;

    const HttpResponse response = config.transport->get(request);
    detail::ensure_success(response);
    return response.body;
}

} // namespace

Client::Client(std::string api_key) : Client(ClientConfig{std::move(api_key)}) {}

Client::Client(ClientConfig config) : config_(std::move(config)) {
    validate_and_normalise(config_);
    if (!config_.transport) {
        config_.transport = detail::make_curl_transport();
    }
}

Address Client::convert_to_3wa(Coordinates coordinates, const ConvertTo3waOptions& options) const {
    return detail::parse_address(perform_get(
        config_, "/convert-to-3wa", detail::convert_to_3wa_query(coordinates, options, "json")));
}

GeoJsonFeatureCollection Client::convert_to_3wa_geojson(Coordinates coordinates,
                                                        const ConvertTo3waOptions& options) const {
    return detail::parse_geojson(perform_get(
        config_, "/convert-to-3wa", detail::convert_to_3wa_query(coordinates, options, "geojson")));
}

Address Client::convert_to_coordinates(const std::string& words) const {
    return detail::parse_address(perform_get(config_, "/convert-to-coordinates",
                                             detail::convert_to_coordinates_query(words, "json")));
}

GeoJsonFeatureCollection Client::convert_to_coordinates_geojson(const std::string& words) const {
    return detail::parse_geojson(
        perform_get(config_, "/convert-to-coordinates",
                    detail::convert_to_coordinates_query(words, "geojson")));
}

AutosuggestResponse Client::autosuggest(const std::string& input,
                                        const AutosuggestOptions& options) const {
    return detail::parse_autosuggest(
        perform_get(config_, "/autosuggest", detail::autosuggest_query(input, options, "json")));
}

AutosuggestWithCoordinatesResponse
Client::autosuggest_with_coordinates(const std::string& input,
                                     const AutosuggestOptions& options) const {
    return detail::parse_autosuggest_with_coordinates(
        perform_get(config_, "/autosuggest-with-coordinates",
                    detail::autosuggest_query(input, options, "json")));
}

GridSectionResponse Client::grid_section(BoundingBox bounding_box) const {
    return detail::parse_grid_section(
        perform_get(config_, "/grid-section", detail::grid_section_query(bounding_box, "json")));
}

GeoJsonFeatureCollection Client::grid_section_geojson(BoundingBox bounding_box) const {
    return detail::parse_geojson(
        perform_get(config_, "/grid-section", detail::grid_section_query(bounding_box, "geojson")));
}

AvailableLanguagesResponse Client::available_languages() const {
    return detail::parse_available_languages(perform_get(config_, "/available-languages", {}));
}

bool Client::is_valid_3wa(const std::string& text) const {
    if (!is_possible_3wa(text)) {
        return false;
    }

    const AutosuggestResponse response =
        autosuggest(text, AutosuggestOptions{}.number_of_results(1));
    if (response.suggestions.empty()) {
        return false;
    }
    return detail::normalise_3wa(response.suggestions.front().words) == detail::normalise_3wa(text);
}

} // namespace what3words
