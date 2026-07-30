#include <cstdlib>
#include <iostream>
#include <string>

#include <what3words/api.hpp>

int main() {
    const char* api_key = std::getenv("W3W_API_KEY");
    if (api_key == nullptr || std::string(api_key).empty()) {
        std::cerr << "Set W3W_API_KEY before running this example.\n";
        return 1;
    }

    try {
        what3words::ClientConfig config;
        config.api_key = api_key;
        const what3words::Client client(config);

        const auto options = what3words::AutosuggestOptions{}
                                 .focus({51.4243877, -0.3474524})
                                 .clip_to_countries({"GB", "DE"})
                                 .number_of_results(3);
        const auto response = client.autosuggest("filled.count.so", options);
        for (const auto& suggestion : response.suggestions) {
            std::cout << "///" << suggestion.words << " — " << suggestion.nearest_place << '\n';
        }
    } catch (const what3words::Error& error) {
        std::cerr << error.what() << '\n';
        return 2;
    }
}
