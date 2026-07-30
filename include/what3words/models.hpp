#pragma once

#include <map>
#include <optional>
#include <string>
#include <variant>
#include <vector>

namespace what3words {

struct Coordinates {
    double lat{0.0};
    double lng{0.0};
};

struct BoundingBox {
    Coordinates southwest;
    Coordinates northeast;
};

struct Circle {
    Coordinates center;
    double radius_km{0.0};
};

struct Polygon {
    std::vector<Coordinates> points;
};

using Square = BoundingBox;

struct Address {
    std::string country;
    Square square;
    std::string nearest_place;
    Coordinates coordinates;
    std::string words;
    std::string language;
    std::optional<std::string> locale;
    std::string map_url;
};

struct Suggestion {
    std::string words;
    std::string country;
    std::string nearest_place;
    std::string language;
    std::optional<std::string> locale;
    int rank{0};
    std::optional<double> distance_to_focus_km;
};

struct SuggestionWithCoordinates {
    std::string words;
    std::string country;
    Square square;
    std::string nearest_place;
    Coordinates coordinates;
    std::string language;
    std::optional<std::string> locale;
    int rank{0};
    std::optional<double> distance_to_focus_km;
    std::string map_url;
};

struct AutosuggestResponse {
    std::vector<Suggestion> suggestions;
};

struct AutosuggestWithCoordinatesResponse {
    std::vector<SuggestionWithCoordinates> suggestions;
};

struct GridLine {
    Coordinates start;
    Coordinates end;
};

struct GridSectionResponse {
    std::vector<GridLine> lines;
};

struct Locale {
    std::string code;
    std::string name;
    std::string native_name;
};

struct Language {
    std::string code;
    std::string name;
    std::string native_name;
    std::vector<Locale> locales;
};

struct AvailableLanguagesResponse {
    std::vector<Language> languages;
};

using GeoJsonPoint = std::vector<double>;
using GeoJsonLineString = std::vector<GeoJsonPoint>;
using GeoJsonMultiLineString = std::vector<GeoJsonLineString>;
using GeoJsonCoordinates = std::variant<GeoJsonPoint, GeoJsonLineString, GeoJsonMultiLineString>;
using GeoJsonProperty = std::variant<std::monostate, bool, double, std::string>;

struct GeoJsonGeometry {
    std::string type;
    GeoJsonCoordinates coordinates;
};

struct GeoJsonFeature {
    std::string type;
    std::vector<double> bbox;
    GeoJsonGeometry geometry;
    std::map<std::string, GeoJsonProperty> properties;
};

struct GeoJsonFeatureCollection {
    std::string type;
    std::vector<GeoJsonFeature> features;
};

} // namespace what3words
