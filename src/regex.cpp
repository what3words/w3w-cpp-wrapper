#include <what3words/client.hpp>

#include <algorithm>
#include <array>
#include <cctype>
#include <cstdint>
#include <regex>
#include <string_view>
#include <vector>

namespace what3words {
namespace {

constexpr std::array<std::string_view, 13> separators{
    ".",
    "\xEF\xBD\xA1", // U+FF61
    "\xE3\x80\x82", // U+3002
    "\xEF\xBD\xA5", // U+FF65
    "\xE3\x83\xBB", // U+30FB
    "\xEF\xB8\x92", // U+FE12
    "\xE1\x9F\x94", // U+17D4
    "\xD6\x89",     // U+0589
    "\xE1\x81\x8B", // U+104B
    "\xDB\x94",     // U+06D4
    "\xE1\x8D\xA2", // U+1362
    "\xE0\xA5\xA4", // U+0964
    "\xE3\x80\x82", // U+3002 (documented duplicate)
};

bool starts_with_at(const std::string& value, std::size_t offset, std::string_view prefix) {
    return offset + prefix.size() <= value.size() &&
           value.compare(offset, prefix.size(), prefix) == 0;
}

std::size_t separator_length_at(const std::string& value, std::size_t offset) {
    for (const auto separator : separators) {
        if (starts_with_at(value, offset, separator)) {
            return separator.size();
        }
    }
    return 0;
}

bool is_forbidden_ascii(unsigned char character) {
    if (character >= '0' && character <= '9') {
        return true;
    }
    if (character <= 0x20U || character == 0x7FU) {
        return true;
    }
    constexpr std::string_view punctuation = "`~!@#$%^&*()+-_=[]{}\\|'<>.,?/\";:";
    return character < 0x80U &&
           punctuation.find(static_cast<char>(character)) != std::string_view::npos;
}

bool valid_plain_word(const std::string& word) {
    if (word.empty()) {
        return false;
    }
    for (std::size_t index = 0; index < word.size();) {
        const unsigned char character = static_cast<unsigned char>(word[index]);
        if (character < 0x80U) {
            if (is_forbidden_ascii(character)) {
                return false;
            }
            ++index;
            continue;
        }
        if (starts_with_at(word, index, "\xC2\xA0")) {
            return false;
        }
        ++index;
        while (index < word.size() && (static_cast<unsigned char>(word[index]) & 0xC0U) == 0x80U) {
            ++index;
        }
    }
    return true;
}

std::vector<std::string> split_internal_spaces(const std::string& word) {
    std::vector<std::string> parts;
    std::string current;
    for (std::size_t index = 0; index < word.size();) {
        std::size_t delimiter_length = 0;
        if (word[index] == ' ') {
            delimiter_length = 1;
        } else if (starts_with_at(word, index, "\xC2\xA0")) {
            delimiter_length = 2;
        }

        if (delimiter_length != 0) {
            if (current.empty()) {
                return {};
            }
            parts.push_back(std::move(current));
            current.clear();
            index += delimiter_length;
            continue;
        }
        current.push_back(word[index]);
        ++index;
    }
    if (current.empty()) {
        return {};
    }
    parts.push_back(std::move(current));
    return parts;
}

bool valid_words(const std::vector<std::string>& words) {
    if (words.size() != 3) {
        return false;
    }

    std::optional<std::size_t> vietnamese_space_count;
    for (const auto& word : words) {
        const auto parts = split_internal_spaces(word);
        if (parts.empty()) {
            return false;
        }
        const std::size_t spaces = parts.size() - 1;
        if (spaces > 3) {
            return false;
        }
        if (!vietnamese_space_count) {
            vietnamese_space_count = spaces;
        } else if (*vietnamese_space_count != spaces) {
            return false;
        }
        if (!std::all_of(parts.begin(), parts.end(), valid_plain_word)) {
            return false;
        }
    }
    return true;
}

std::vector<std::string> split_3wa(const std::string& input) {
    std::string text = input;
    if (text.rfind("///", 0) == 0) {
        text.erase(0, 3);
    }

    std::vector<std::string> words;
    std::size_t word_start = 0;
    for (std::size_t index = 0; index < text.size();) {
        const std::size_t separator_length = separator_length_at(text, index);
        if (separator_length == 0) {
            ++index;
            continue;
        }
        words.push_back(text.substr(word_start, index - word_start));
        index += separator_length;
        word_start = index;
    }
    words.push_back(text.substr(word_start));
    return words;
}

} // namespace

bool is_possible_3wa(const std::string& text) { return valid_words(split_3wa(text)); }

std::vector<std::string> find_possible_3wa(const std::string& text) {
    // std::regex operates on bytes, so the high-byte branch deliberately accepts
    // complete UTF-8 byte sequences as word content. Matches are validated by the
    // stricter parser before being returned.
    static const std::regex candidate(
        R"((?:[A-Za-z]|[\x80-\xFF])+(?:\.|\xEF\xBD\xA1|\xE3\x80\x82|\xEF\xBD\xA5|\xE3\x83\xBB|\xEF\xB8\x92|\xE1\x9F\x94|\xD6\x89|\xE1\x81\x8B|\xDB\x94|\xE1\x8D\xA2|\xE0\xA5\xA4)(?:[A-Za-z]|[\x80-\xFF])+(?:\.|\xEF\xBD\xA1|\xE3\x80\x82|\xEF\xBD\xA5|\xE3\x83\xBB|\xEF\xB8\x92|\xE1\x9F\x94|\xD6\x89|\xE1\x81\x8B|\xDB\x94|\xE1\x8D\xA2|\xE0\xA5\xA4)(?:[A-Za-z]|[\x80-\xFF])+)");

    std::vector<std::string> results;
    for (std::sregex_iterator match(text.begin(), text.end(), candidate), end; match != end;
         ++match) {
        const std::string value = match->str();
        if (is_possible_3wa(value)) {
            results.push_back(value);
        }
    }
    return results;
}

bool did_you_mean(const std::string& text) {
    if (is_possible_3wa(text)) {
        return false;
    }

    std::string candidate = text;
    if (candidate.rfind("///", 0) == 0) {
        candidate.erase(0, 3);
    } else if (candidate.rfind('/', 0) == 0) {
        candidate.erase(0, 1);
    }

    static const std::regex likely_separator(R"([\s,:;/\\|_+&^-]{1,2})");
    candidate = std::regex_replace(candidate, likely_separator, ".");
    return is_possible_3wa(candidate);
}

namespace detail {

std::string normalise_3wa(const std::string& text) {
    const auto words = split_3wa(text);
    if (!valid_words(words)) {
        return text;
    }
    return words[0] + '.' + words[1] + '.' + words[2];
}

} // namespace detail
} // namespace what3words
