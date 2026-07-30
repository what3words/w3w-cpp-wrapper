#pragma once

#include <memory>
#include <string>
#include <utility>
#include <vector>

#include <what3words/models.hpp>
#include <what3words/options.hpp>
#include <what3words/transport.hpp>

namespace what3words::detail {

using Query = std::vector<std::pair<std::string, std::string>>;

[[nodiscard]] std::string append_query(const std::string& base_url, const std::string& path,
                                       const Query& query);
[[nodiscard]] std::string format_number(double value);
[[nodiscard]] std::string format_coordinates(Coordinates coordinates);
[[nodiscard]] Query convert_to_3wa_query(Coordinates coordinates,
                                         const ConvertTo3waOptions& options,
                                         const std::string& format);
[[nodiscard]] Query convert_to_coordinates_query(const std::string& words,
                                                 const std::string& format);
[[nodiscard]] Query autosuggest_query(const std::string& input, const AutosuggestOptions& options,
                                      const std::string& format);
[[nodiscard]] Query grid_section_query(BoundingBox bounding_box, const std::string& format);

void validate_coordinates(Coordinates coordinates, const std::string& field_name);
void validate_bounding_box(BoundingBox bounding_box, const std::string& field_name);
void validate_polygon(const Polygon& polygon);

void ensure_success(const HttpResponse& response);
[[nodiscard]] Address parse_address(const std::string& body);
[[nodiscard]] AutosuggestResponse parse_autosuggest(const std::string& body);
[[nodiscard]] AutosuggestWithCoordinatesResponse
parse_autosuggest_with_coordinates(const std::string& body);
[[nodiscard]] GridSectionResponse parse_grid_section(const std::string& body);
[[nodiscard]] AvailableLanguagesResponse parse_available_languages(const std::string& body);
[[nodiscard]] GeoJsonFeatureCollection parse_geojson(const std::string& body);

[[nodiscard]] std::shared_ptr<Transport> make_curl_transport();
[[nodiscard]] std::string normalise_3wa(const std::string& text);

} // namespace what3words::detail
