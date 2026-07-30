#include <what3words/options.hpp>

#include <algorithm>
#include <cctype>
#include <cmath>
#include <utility>

#include <what3words/errors.hpp>

#include "detail.hpp"

namespace what3words {
namespace {

void require_non_empty(const std::string& value, const char* field_name) {
    if (value.empty()) {
        throw InvalidArgumentError(std::string(field_name) + " must not be empty");
    }
}

void require_result_count(int value, const char* field_name) {
    if (value < 1 || value > 100) {
        throw InvalidArgumentError(std::string(field_name) + " must be between 1 and 100");
    }
}

std::string normalise_country(std::string value) {
    if (value.size() != 2 || !std::all_of(value.begin(), value.end(), [](unsigned char character) {
            return std::isalpha(character) != 0;
        })) {
        throw InvalidArgumentError("country codes must contain exactly two ASCII letters");
    }

    std::transform(value.begin(), value.end(), value.begin(), [](unsigned char character) {
        return static_cast<char>(std::toupper(character));
    });
    return value;
}

} // namespace

ConvertTo3waOptions& ConvertTo3waOptions::language(std::string value) {
    require_non_empty(value, "language");
    language_ = std::move(value);
    return *this;
}

ConvertTo3waOptions& ConvertTo3waOptions::locale(std::string value) {
    require_non_empty(value, "locale");
    locale_ = std::move(value);
    return *this;
}

const std::optional<std::string>& ConvertTo3waOptions::language_value() const noexcept {
    return language_;
}

const std::optional<std::string>& ConvertTo3waOptions::locale_value() const noexcept {
    return locale_;
}

AutosuggestOptions& AutosuggestOptions::focus(Coordinates value) {
    detail::validate_coordinates(value, "focus");
    focus_ = value;
    return *this;
}

AutosuggestOptions& AutosuggestOptions::number_of_focus_results(int value) {
    require_result_count(value, "number of focus results");
    number_of_focus_results_ = value;
    return *this;
}

AutosuggestOptions& AutosuggestOptions::clip_to_countries(std::vector<std::string> values) {
    if (values.empty()) {
        throw InvalidArgumentError("at least one clip-to country is required");
    }
    for (auto& value : values) {
        value = normalise_country(std::move(value));
    }
    countries_ = std::move(values);
    return *this;
}

AutosuggestOptions&
AutosuggestOptions::clip_to_countries(std::initializer_list<std::string> values) {
    return clip_to_countries(std::vector<std::string>(values));
}

AutosuggestOptions& AutosuggestOptions::clip_to_circle(Circle value) {
    detail::validate_coordinates(value.center, "clip-to circle center");
    if (!std::isfinite(value.radius_km) || value.radius_km <= 0.0) {
        throw InvalidArgumentError("clip-to circle radius must be a positive number");
    }
    circle_ = value;
    return *this;
}

AutosuggestOptions& AutosuggestOptions::clip_to_bounding_box(BoundingBox value) {
    detail::validate_bounding_box(value, "clip-to bounding box");
    bounding_box_ = value;
    return *this;
}

AutosuggestOptions& AutosuggestOptions::clip_to_polygon(Polygon value) {
    detail::validate_polygon(value);
    polygon_ = std::move(value);
    return *this;
}

AutosuggestOptions& AutosuggestOptions::language(std::string value) {
    require_non_empty(value, "language");
    language_ = std::move(value);
    return *this;
}

AutosuggestOptions& AutosuggestOptions::locale(std::string value) {
    require_non_empty(value, "locale");
    locale_ = std::move(value);
    return *this;
}

AutosuggestOptions& AutosuggestOptions::input_type(InputType value) {
    input_type_ = value;
    return *this;
}

AutosuggestOptions& AutosuggestOptions::number_of_results(int value) {
    require_result_count(value, "number of results");
    number_of_results_ = value;
    return *this;
}

AutosuggestOptions& AutosuggestOptions::prefer_land(bool value) {
    prefer_land_ = value;
    return *this;
}

const std::optional<Coordinates>& AutosuggestOptions::focus_value() const noexcept {
    return focus_;
}

const std::optional<int>& AutosuggestOptions::number_of_focus_results_value() const noexcept {
    return number_of_focus_results_;
}

const std::vector<std::string>& AutosuggestOptions::countries_value() const noexcept {
    return countries_;
}

const std::optional<Circle>& AutosuggestOptions::circle_value() const noexcept { return circle_; }

const std::optional<BoundingBox>& AutosuggestOptions::bounding_box_value() const noexcept {
    return bounding_box_;
}

const std::optional<Polygon>& AutosuggestOptions::polygon_value() const noexcept {
    return polygon_;
}

const std::optional<std::string>& AutosuggestOptions::language_value() const noexcept {
    return language_;
}

const std::optional<std::string>& AutosuggestOptions::locale_value() const noexcept {
    return locale_;
}

const std::optional<InputType>& AutosuggestOptions::input_type_value() const noexcept {
    return input_type_;
}

const std::optional<int>& AutosuggestOptions::number_of_results_value() const noexcept {
    return number_of_results_;
}

const std::optional<bool>& AutosuggestOptions::prefer_land_value() const noexcept {
    return prefer_land_;
}

} // namespace what3words
