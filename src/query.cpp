#include "detail.hpp"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <iomanip>
#include <limits>
#include <sstream>

#include <what3words/errors.hpp>

namespace what3words::detail {
namespace {

std::string percent_encode(const std::string& value) {
    constexpr char hex[] = "0123456789ABCDEF";
    std::string encoded;
    encoded.reserve(value.size());

    for (const char raw_character : value) {
        const auto character = static_cast<unsigned char>(raw_character);
        const bool unreserved = (character >= 'A' && character <= 'Z') ||
                                (character >= 'a' && character <= 'z') ||
                                (character >= '0' && character <= '9') || character == '-' ||
                                character == '.' || character == '_' || character == '~';
        if (unreserved) {
            encoded.push_back(static_cast<char>(character));
        } else {
            encoded.push_back('%');
            encoded.push_back(hex[(character >> 4U) & 0x0FU]);
            encoded.push_back(hex[character & 0x0FU]);
        }
    }
    return encoded;
}

std::string join(const std::vector<std::string>& values, const char delimiter) {
    std::ostringstream output;
    for (std::size_t index = 0; index < values.size(); ++index) {
        if (index != 0) {
            output << delimiter;
        }
        output << values[index];
    }
    return output.str();
}

std::string input_type_name(InputType value) {
    switch (value) {
    case InputType::text:
        return "text";
    case InputType::vocon_hybrid:
        return "vocon-hybrid";
    case InputType::nmdp_asr:
        return "nmdp-asr";
    case InputType::generic_voice:
        return "generic-voice";
    case InputType::speechmatics:
        return "speechmatics";
    case InputType::vin_big_data:
        return "vin-big-data";
    }
    throw InvalidArgumentError("unsupported AutoSuggest input type");
}

std::string format_bounding_box(BoundingBox value) {
    return format_coordinates(value.southwest) + ',' + format_coordinates(value.northeast);
}

} // namespace

std::string append_query(const std::string& base_url, const std::string& path, const Query& query) {
    std::ostringstream output;
    output << base_url << path;
    if (!query.empty()) {
        output << '?';
        for (std::size_t index = 0; index < query.size(); ++index) {
            if (index != 0) {
                output << '&';
            }
            output << percent_encode(query[index].first) << '='
                   << percent_encode(query[index].second);
        }
    }
    return output.str();
}

std::string format_number(double value) {
    if (!std::isfinite(value)) {
        throw InvalidArgumentError("numeric query values must be finite");
    }
    std::ostringstream output;
    output << std::setprecision(15) << value;
    return output.str();
}

std::string format_coordinates(Coordinates coordinates) {
    return format_number(coordinates.lat) + ',' + format_number(coordinates.lng);
}

void validate_coordinates(Coordinates coordinates, const std::string& field_name) {
    if (!std::isfinite(coordinates.lat) || coordinates.lat < -90.0 || coordinates.lat > 90.0) {
        throw InvalidArgumentError(field_name +
                                   " latitude must be a finite number between -90 and 90");
    }
    if (!std::isfinite(coordinates.lng)) {
        throw InvalidArgumentError(field_name + " longitude must be finite");
    }
}

void validate_bounding_box(BoundingBox bounding_box, const std::string& field_name) {
    validate_coordinates(bounding_box.southwest, field_name + " southwest");
    validate_coordinates(bounding_box.northeast, field_name + " northeast");
    if (bounding_box.southwest.lat > bounding_box.northeast.lat) {
        throw InvalidArgumentError(field_name +
                                   " southwest latitude must not exceed northeast latitude");
    }
    if (bounding_box.southwest.lng > bounding_box.northeast.lng) {
        throw InvalidArgumentError(field_name +
                                   " southwest longitude must not exceed northeast longitude");
    }
}

void validate_polygon(const Polygon& polygon) {
    if (polygon.points.size() < 4 || polygon.points.size() > 25) {
        throw InvalidArgumentError("clip-to polygon must contain between 4 and 25 points");
    }
    for (const auto point : polygon.points) {
        validate_coordinates(point, "clip-to polygon");
    }
    const auto first = polygon.points.front();
    const auto last = polygon.points.back();
    if (first.lat != last.lat || first.lng != last.lng) {
        throw InvalidArgumentError("clip-to polygon must be closed by repeating the first point");
    }
}

Query convert_to_3wa_query(Coordinates coordinates, const ConvertTo3waOptions& options,
                           const std::string& format) {
    validate_coordinates(coordinates, "coordinates");
    Query query{{"coordinates", format_coordinates(coordinates)}};
    if (options.language_value()) {
        query.emplace_back("language", *options.language_value());
    }
    if (options.locale_value()) {
        query.emplace_back("locale", *options.locale_value());
    }
    query.emplace_back("format", format);
    return query;
}

Query convert_to_coordinates_query(const std::string& words, const std::string& format) {
    if (words.empty()) {
        throw InvalidArgumentError("words must not be empty");
    }
    return {{"words", words}, {"format", format}};
}

Query autosuggest_query(const std::string& input, const AutosuggestOptions& options,
                        const std::string& format) {
    if (input.empty()) {
        throw InvalidArgumentError("AutoSuggest input must not be empty");
    }
    if (options.input_type_value() && *options.input_type_value() != InputType::text &&
        !options.language_value()) {
        throw InvalidArgumentError("language is required for voice AutoSuggest input");
    }

    Query query{{"input", input}};
    if (options.focus_value()) {
        query.emplace_back("focus", format_coordinates(*options.focus_value()));
    }
    if (options.number_of_focus_results_value()) {
        query.emplace_back("n-focus-results",
                           std::to_string(*options.number_of_focus_results_value()));
    }
    if (!options.countries_value().empty()) {
        query.emplace_back("clip-to-country", join(options.countries_value(), ','));
    }
    if (options.circle_value()) {
        query.emplace_back("clip-to-circle", format_coordinates(options.circle_value()->center) +
                                                 ',' +
                                                 format_number(options.circle_value()->radius_km));
    }
    if (options.bounding_box_value()) {
        validate_bounding_box(*options.bounding_box_value(), "clip-to bounding box");
        query.emplace_back("clip-to-bounding-box",
                           format_bounding_box(*options.bounding_box_value()));
    }
    if (options.polygon_value()) {
        validate_polygon(*options.polygon_value());
        std::vector<std::string> points;
        points.reserve(options.polygon_value()->points.size());
        for (const auto point : options.polygon_value()->points) {
            points.push_back(format_coordinates(point));
        }
        query.emplace_back("clip-to-polygon", join(points, ','));
    }
    if (options.language_value()) {
        query.emplace_back("language", *options.language_value());
    }
    if (options.locale_value()) {
        query.emplace_back("locale", *options.locale_value());
    }
    if (options.input_type_value()) {
        query.emplace_back("input-type", input_type_name(*options.input_type_value()));
    }
    if (options.number_of_results_value()) {
        query.emplace_back("n-results", std::to_string(*options.number_of_results_value()));
    }
    if (options.prefer_land_value()) {
        query.emplace_back("prefer-land", *options.prefer_land_value() ? "true" : "false");
    }
    query.emplace_back("format", format);
    return query;
}

Query grid_section_query(BoundingBox bounding_box, const std::string& format) {
    validate_bounding_box(bounding_box, "bounding box");
    return {
        {"bounding-box", format_bounding_box(bounding_box)},
        {"format", format},
    };
}

} // namespace what3words::detail
