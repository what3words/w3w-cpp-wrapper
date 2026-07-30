#include <string_view>

#include <what3words/api.hpp>

int main() {
    static_assert(what3words::version == std::string_view{"1.0.0"});
    const what3words::Client client("package-test-key");
    const what3words::Square square{{51.0, -0.2}, {51.1, -0.1}};
    const what3words::BoundingBox bounding_box = square;
    static_cast<void>(client);
    static_cast<void>(bounding_box);
    return what3words::is_possible_3wa("filled.count.soap") ? 0 : 1;
}
