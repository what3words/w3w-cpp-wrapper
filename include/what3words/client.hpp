#pragma once

#include <chrono>
#include <map>
#include <memory>
#include <string>

#include <what3words/export.hpp>
#include <what3words/models.hpp>
#include <what3words/options.hpp>
#include <what3words/transport.hpp>

namespace what3words {

WHAT3WORDS_API_MSVC_WARNING_PUSH

struct ClientConfig {
    std::string api_key;
    std::string base_url{"https://api.what3words.com/v3"};
    std::chrono::milliseconds connect_timeout{5000};
    std::chrono::milliseconds request_timeout{10000};
    std::string user_agent;
    std::map<std::string, std::string> additional_headers;
    std::shared_ptr<Transport> transport;
};

class WHAT3WORDS_API Client {
  public:
    explicit Client(std::string api_key);
    explicit Client(ClientConfig config);

    [[nodiscard]] Address convert_to_3wa(Coordinates coordinates,
                                         const ConvertTo3waOptions& options = {}) const;
    [[nodiscard]] GeoJsonFeatureCollection
    convert_to_3wa_geojson(Coordinates coordinates, const ConvertTo3waOptions& options = {}) const;

    [[nodiscard]] Address convert_to_coordinates(const std::string& words) const;
    [[nodiscard]] GeoJsonFeatureCollection
    convert_to_coordinates_geojson(const std::string& words) const;

    [[nodiscard]] AutosuggestResponse autosuggest(const std::string& input,
                                                  const AutosuggestOptions& options = {}) const;

    [[nodiscard]] AutosuggestWithCoordinatesResponse
    autosuggest_with_coordinates(const std::string& input,
                                 const AutosuggestOptions& options = {}) const;

    [[nodiscard]] GridSectionResponse grid_section(BoundingBox bounding_box) const;
    [[nodiscard]] GeoJsonFeatureCollection grid_section_geojson(BoundingBox bounding_box) const;

    [[nodiscard]] AvailableLanguagesResponse available_languages() const;
    [[nodiscard]] bool is_valid_3wa(const std::string& text) const;

  private:
    ClientConfig config_;
};

[[nodiscard]] WHAT3WORDS_API bool is_possible_3wa(const std::string& text);
[[nodiscard]] WHAT3WORDS_API std::vector<std::string> find_possible_3wa(const std::string& text);
[[nodiscard]] WHAT3WORDS_API bool did_you_mean(const std::string& text);

WHAT3WORDS_API_MSVC_WARNING_POP

} // namespace what3words
