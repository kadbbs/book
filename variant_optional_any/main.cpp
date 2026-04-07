#include <any>
#include <iostream>
#include <optional>
#include <string>
#include <variant>

std::optional<int> parse_positive_int(const std::string& text) {
    try {
        int value = std::stoi(text);
        if (value > 0) {
            return value;
        }
    } catch (...) {
    }
    return std::nullopt;
}

int main() {
    std::optional<int> port = parse_positive_int("8080");
    if (port) {
        std::cout << "optional port = " << *port << '\n';
    }

    std::variant<int, std::string> result = std::string("ready");
    std::visit([](const auto& value) {
        std::cout << "variant holds: " << value << '\n';
    }, result);

    std::any value = 42;
    std::cout << "any int = " << std::any_cast<int>(value) << '\n';

    value = std::string("dynamic payload");
    std::cout << "any string = " << std::any_cast<std::string>(value) << '\n';
    return 0;
}
