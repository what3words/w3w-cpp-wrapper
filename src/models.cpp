#include "detail.hpp"

#include <functional>
#include <sstream>
#include <utility>

#include <nlohmann/json.hpp>

#include <what3words/errors.hpp>

namespace what3words::detail {
namespace {

using Json = nlohmann::json;

template<typename Result, typename Parser>
Result parse_document(const std::string& body, const char* response_name, Parser parser) {
    try {
        const Json document = Json::parse(body);
        return parser(document);
    } catch (const ParseError&) {
        throw;
    } catch (const std::exception& error) {
        throw ParseError(std::string("failed to parse ") + response_name +
                         " response: " + error.what());
    }
}

std::optional<std::string> optional_string(const Json& object, const char* key) {
    const auto iterator = object.find(key);
    if (iterator == object.end() || iterator->is_null()) {
        return std::nullopt;
    }
    return iterator->get<std::string>();
}

std::optional<double> optional_number(const Json& object, const char* key) {
    const auto iterator = object.find(key);
    if (iterator == object.end() || iterator->is_null()) {
        return std::nullopt;
    }
    return iterator->get<double>();
}

Coordinates parse_coordinates_value(const Json& value) {
    return {
        value.at("lat").get<double>(),
        value.at("lng").get<double>(),
    };
}

Square parse_square(const Json& value) {
    return {
        parse_coordinates_value(value.at("southwest")),
        parse_coordinates_value(value.at("northeast")),
    };
}

Address parse_address_value(const Json& value) {
    return {
        value.at("country").get<std::string>(),
        parse_square(value.at("square")),
        value.at("nearestPlace").get<std::string>(),
        parse_coordinates_value(value.at("coordinates")),
        value.at("words").get<std::string>(),
        value.at("language").get<std::string>(),
        optional_string(value, "locale"),
        value.at("map").get<std::string>(),
    };
}

Suggestion parse_suggestion(const Json& value) {
    Suggestion result;
    result.words = value.at("words").get<std::string>();
    result.country = value.at("country").get<std::string>();
    result.nearest_place = value.at("nearestPlace").get<std::string>();
    result.language = value.at("language").get<std::string>();
    result.locale = optional_string(value, "locale");
    result.rank = value.value("rank", 0);
    result.distance_to_focus_km = optional_number(value, "distanceToFocusKm");
    return result;
}

SuggestionWithCoordinates parse_suggestion_with_coordinates(const Json& value) {
    SuggestionWithCoordinates result;
    result.words = value.at("words").get<std::string>();
    result.country = value.at("country").get<std::string>();
    result.square = parse_square(value.at("square"));
    result.nearest_place = value.at("nearestPlace").get<std::string>();
    result.coordinates = parse_coordinates_value(value.at("coordinates"));
    result.language = value.at("language").get<std::string>();
    result.locale = optional_string(value, "locale");
    result.rank = value.value("rank", 0);
    result.distance_to_focus_km = optional_number(value, "distanceToFocusKm");
    result.map_url = value.value("map", std::string{});
    return result;
}

GeoJsonPoint parse_point(const Json& value) {
    GeoJsonPoint result;
    result.reserve(value.size());
    for (const auto& coordinate : value) {
        result.push_back(coordinate.get<double>());
    }
    return result;
}

GeoJsonLineString parse_line_string(const Json& value) {
    GeoJsonLineString result;
    result.reserve(value.size());
    for (const auto& point : value) {
        result.push_back(parse_point(point));
    }
    return result;
}

GeoJsonMultiLineString parse_multi_line_string(const Json& value) {
    GeoJsonMultiLineString result;
    result.reserve(value.size());
    for (const auto& line : value) {
        result.push_back(parse_line_string(line));
    }
    return result;
}

GeoJsonCoordinates parse_geojson_coordinates(const Json& value) {
    if (!value.is_array()) {
        throw ParseError("GeoJSON geometry coordinates must be an array");
    }
    if (value.empty() || value.front().is_number()) {
        return parse_point(value);
    }
    if (value.front().is_array() && (value.front().empty() || value.front().front().is_number())) {
        return parse_line_string(value);
    }
    if (value.front().is_array() && !value.front().empty() && value.front().front().is_array()) {
        return parse_multi_line_string(value);
    }
    throw ParseError("unsupported GeoJSON coordinate nesting");
}

GeoJsonProperty parse_property(const Json& value) {
    if (value.is_null()) {
        return std::monostate{};
    }
    if (value.is_boolean()) {
        return value.get<bool>();
    }
    if (value.is_number()) {
        return value.get<double>();
    }
    if (value.is_string()) {
        return value.get<std::string>();
    }
    return value.dump();
}

GeoJsonFeature parse_feature(const Json& value) {
    GeoJsonFeature result;
    result.type = value.value("type", std::string{"Feature"});

    const auto bbox = value.find("bbox");
    const auto legacy_bbox = value.find("Bbox");
    const auto selected_bbox = bbox != value.end() ? bbox : legacy_bbox;
    if (selected_bbox != value.end() && selected_bbox->is_array()) {
        result.bbox = selected_bbox->get<std::vector<double>>();
    }

    const auto& geometry = value.at("geometry");
    result.geometry.type = geometry.at("type").get<std::string>();
    result.geometry.coordinates = parse_geojson_coordinates(geometry.at("coordinates"));

    const auto properties = value.find("properties");
    if (properties != value.end() && properties->is_object()) {
        for (const auto& [key, property] : properties->items()) {
            result.properties.emplace(key, parse_property(property));
        }
    }
    return result;
}

} // namespace

void ensure_success(const HttpResponse& response) {
    const bool status_success = response.status_code >= 200 && response.status_code < 300;

    try {
        const Json document = Json::parse(response.body);
        const auto error_wrapper = document.find("error");
        if (error_wrapper != document.end() && error_wrapper->is_object()) {
            throw ApiError(response.status_code, error_wrapper->value("code", std::string{}),
                           error_wrapper->value("message", std::string{}));
        }
    } catch (const ApiError&) {
        throw;
    } catch (const std::exception&) {
        if (!status_success) {
            std::ostringstream message;
            message << "HTTP request failed with status " << response.status_code;
            throw HttpError(response.status_code, message.str());
        }
        return;
    }

    if (!status_success) {
        std::ostringstream message;
        message << "HTTP request failed with status " << response.status_code;
        throw HttpError(response.status_code, message.str());
    }
}

Address parse_address(const std::string& body) {
    return parse_document<Address>(body, "address",
                                   [](const Json& value) { return parse_address_value(value); });
}

AutosuggestResponse parse_autosuggest(const std::string& body) {
    return parse_document<AutosuggestResponse>(body, "AutoSuggest", [](const Json& value) {
        AutosuggestResponse result;
        for (const auto& suggestion : value.at("suggestions")) {
            result.suggestions.push_back(parse_suggestion(suggestion));
        }
        return result;
    });
}

AutosuggestWithCoordinatesResponse parse_autosuggest_with_coordinates(const std::string& body) {
    return parse_document<AutosuggestWithCoordinatesResponse>(
        body, "AutoSuggest with coordinates", [](const Json& value) {
            AutosuggestWithCoordinatesResponse result;
            for (const auto& suggestion : value.at("suggestions")) {
                result.suggestions.push_back(parse_suggestion_with_coordinates(suggestion));
            }
            return result;
        });
}

GridSectionResponse parse_grid_section(const std::string& body) {
    return parse_document<GridSectionResponse>(body, "grid section", [](const Json& value) {
        GridSectionResponse result;
        for (const auto& line : value.at("lines")) {
            result.lines.push_back({parse_coordinates_value(line.at("start")),
                                    parse_coordinates_value(line.at("end"))});
        }
        return result;
    });
}

AvailableLanguagesResponse parse_available_languages(const std::string& body) {
    return parse_document<AvailableLanguagesResponse>(
        body, "available languages", [](const Json& value) {
            AvailableLanguagesResponse result;
            for (const auto& language_value : value.at("languages")) {
                Language language;
                language.code = language_value.at("code").get<std::string>();
                language.name = language_value.at("name").get<std::string>();
                language.native_name = language_value.at("nativeName").get<std::string>();

                const auto locales = language_value.find("locales");
                if (locales != language_value.end() && locales->is_array()) {
                    for (const auto& locale_value : *locales) {
                        language.locales.push_back(
                            {locale_value.at("code").get<std::string>(),
                             locale_value.at("name").get<std::string>(),
                             locale_value.at("nativeName").get<std::string>()});
                    }
                }
                result.languages.push_back(std::move(language));
            }
            return result;
        });
}

GeoJsonFeatureCollection parse_geojson(const std::string& body) {
    return parse_document<GeoJsonFeatureCollection>(body, "GeoJSON", [](const Json& value) {
        GeoJsonFeatureCollection result;
        result.type = value.value("type", std::string{"FeatureCollection"});
        if (result.type == "Feature") {
            result.features.push_back(parse_feature(value));
            result.type = "FeatureCollection";
            return result;
        }
        for (const auto& feature : value.at("features")) {
            result.features.push_back(parse_feature(feature));
        }
        return result;
    });
}

} // namespace what3words::detail
