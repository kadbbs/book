#include <iostream>
#include <string>
#include <utility>

void sink(const std::string& value) {
    std::cout << "sink(const lvalue&) -> " << value << '\n';
}

void sink(std::string&& value) {
    std::cout << "sink(rvalue&&) -> " << value << '\n';
}

template <class T>
void relay(T&& value) {
    sink(std::forward<T>(value));
}

int main() {
    std::string name = "modern cpp";

    relay(name);
    relay(std::string("temporary string"));
    relay("literal converted to string");

    return 0;
}
