#include <cstdlib>
#include <iomanip>
#include <iostream>
#include <memory>
#include <string>

#include <what3words/api.hpp>

std::string api_key_from_environment() {
#if defined(_MSC_VER)
    // MSVC deprecates std::getenv; use _dupenv_s instead.
    char* value = nullptr;
    std::size_t length = 0;
    if (_dupenv_s(&value, &length, "W3W_API_KEY") != 0) {
        return {};
    }

    const std::unique_ptr<char, decltype(&std::free)>
        owned(value, &std::free);
    return owned == nullptr
        ? std::string{}
        : std::string{owned.get()};
#else
    const char* value = std::getenv("W3W_API_KEY");
    return value == nullptr
        ? std::string{}
        : std::string{value};
#endif
}

int main() {
    const std::string api_key =
        api_key_from_environment();
    if (api_key.empty()) {
        std::cerr << "Set W3W_API_KEY before running this example.\n";
        return 1;
    }

    try {
        const what3words::Client client(api_key);

        const auto address =
            client.convert_to_coordinates("filled.count.soap");
        std::cout << std::fixed << std::setprecision(6)
                  << address.coordinates.lat << ", "
                  << address.coordinates.lng << '\n';
        return 0;
    } catch (const what3words::ApiError& error) {
        std::cerr << error.code() << ": " << error.api_message() << '\n';
    } catch (const what3words::Error& error) {
        std::cerr << error.what() << '\n';
    }

    return 2;
}
