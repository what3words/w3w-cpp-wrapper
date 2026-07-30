#pragma once

#include <initializer_list>
#include <optional>
#include <string>
#include <vector>

#include <what3words/export.hpp>
#include <what3words/models.hpp>

namespace what3words {

WHAT3WORDS_API_MSVC_WARNING_PUSH

enum class InputType {
    text,
    vocon_hybrid,
    nmdp_asr,
    generic_voice,
    speechmatics,
    vin_big_data,
};

class WHAT3WORDS_API ConvertTo3waOptions {
  public:
    ConvertTo3waOptions& language(std::string value);
    ConvertTo3waOptions& locale(std::string value);

    [[nodiscard]] const std::optional<std::string>& language_value() const noexcept;
    [[nodiscard]] const std::optional<std::string>& locale_value() const noexcept;

  private:
    std::optional<std::string> language_;
    std::optional<std::string> locale_;
};

class WHAT3WORDS_API AutosuggestOptions {
  public:
    AutosuggestOptions& focus(Coordinates value);
    AutosuggestOptions& number_of_focus_results(int value);
    AutosuggestOptions& clip_to_countries(std::vector<std::string> values);
    AutosuggestOptions& clip_to_countries(std::initializer_list<std::string> values);
    AutosuggestOptions& clip_to_circle(Circle value);
    AutosuggestOptions& clip_to_bounding_box(BoundingBox value);
    AutosuggestOptions& clip_to_polygon(Polygon value);
    AutosuggestOptions& language(std::string value);
    AutosuggestOptions& locale(std::string value);
    AutosuggestOptions& input_type(InputType value);
    AutosuggestOptions& number_of_results(int value);
    AutosuggestOptions& prefer_land(bool value);

    [[nodiscard]] const std::optional<Coordinates>& focus_value() const noexcept;
    [[nodiscard]] const std::optional<int>& number_of_focus_results_value() const noexcept;
    [[nodiscard]] const std::vector<std::string>& countries_value() const noexcept;
    [[nodiscard]] const std::optional<Circle>& circle_value() const noexcept;
    [[nodiscard]] const std::optional<BoundingBox>& bounding_box_value() const noexcept;
    [[nodiscard]] const std::optional<Polygon>& polygon_value() const noexcept;
    [[nodiscard]] const std::optional<std::string>& language_value() const noexcept;
    [[nodiscard]] const std::optional<std::string>& locale_value() const noexcept;
    [[nodiscard]] const std::optional<InputType>& input_type_value() const noexcept;
    [[nodiscard]] const std::optional<int>& number_of_results_value() const noexcept;
    [[nodiscard]] const std::optional<bool>& prefer_land_value() const noexcept;

  private:
    std::optional<Coordinates> focus_;
    std::optional<int> number_of_focus_results_;
    std::vector<std::string> countries_;
    std::optional<Circle> circle_;
    std::optional<BoundingBox> bounding_box_;
    std::optional<Polygon> polygon_;
    std::optional<std::string> language_;
    std::optional<std::string> locale_;
    std::optional<InputType> input_type_;
    std::optional<int> number_of_results_;
    std::optional<bool> prefer_land_;
};

WHAT3WORDS_API_MSVC_WARNING_POP

} // namespace what3words
